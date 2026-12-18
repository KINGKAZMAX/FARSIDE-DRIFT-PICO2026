#!/usr/bin/env python3
"""
FARSIDE DRIFT — Zero-External-Dependency Static Verification Suite
PICO Space Program 2026 (China Region)

Uses ONLY Python 3 standard library + local CLI subprocesses (`sips`, `node`,
`git`, `pico-cli`). Zero third-party Python packages (NO PyYAML, NO Pillow).

Validates:
  1. vibelab.yaml schema, field length limits, mandatory prefix, server tag key,
     feature keys, repo URL regex, and PICO CLI readiness (read-only).
  2. All 7 Vibe Lab visual assets under `assets/` and `vibelab/assets/`:
     JPEG format, exact 1024x1024 / 2560x1440 dimensions, <=4MB / <=5MB limits,
     SHA-256 hashes, and byte-for-byte parity between both directories.
  3. All C++ / C# files under `ue_upgrade/Source/FarsideDriftCore/`:
     `.generated.h` last-include rule, `FARSIDEDRIFTCORE_API` export macros,
     balanced braces/parens/brackets, zero Win64-only headers or NVIDIA modules.
  4. All scripts under `scripts/`:
     Python (`py_compile` to temp dir + `ast.parse`), JS/MJS (`node --check`),
     PowerShell (UTF-8 validity, brace/paren/bracket/quote balance, and strict
     `F:\\` read-only protection checks).
  5. `.gitignore` enforcement via `git check-ignore` and `git ls-files`:
     tracks `vibelab.yaml` & `scripts/windows/`; ignores `.vibelab/`, `/assets/`,
     secrets, keystores, logs, and packaged binaries.
  6. Secret & PII leak scan across all tracked Git files (plus newly created
     workspace scripts/docs) with zero value echo on any finding.
  7. Writes machine-readable JSON (`audit_static_results.json`) and returns
     exit code 0 ONLY on 100% PASS (zero failed checks).
"""

from __future__ import annotations

import argparse
import ast
import datetime as dt
import hashlib
import json
import os
import platform
import py_compile
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, List, Optional, Sequence, Tuple


# ==============================================================================
# Constants & Authoritative Rules
# ==============================================================================

MANDATORY_DESCRIPTION_PREFIX = "【PICO Space Program 参赛作品】"

VALID_VIBELAB_SERVER_TAGS = frozenset(
    {
        "vibelab_server_vibe_app_tag_utility",
        "vibelab_server_vibe_app_tag_productivity",
        "vibelab_server_vibe_app_tag_education",
        "vibelab_server_vibe_app_tag_social_lifestyle",
        "vibelab_server_vibe_app_tag_media_entertainment",
        "vibelab_server_vibe_app_tag_strategy",
        "vibelab_server_vibe_app_tag_role_playing",
        "vibelab_server_vibe_app_tag_casual_puzzle",
        "vibelab_server_vibe_app_tag_action_shooter",
        "vibelab_server_vibe_app_tag_competitive",
        "vibelab_server_all_apps_type_other",
    }
)

VALID_VIBELAB_FEATURES = frozenset(
    {
        "body_tracking",
        "hand_tracking",
        "eye_tracking",
        "expression_simulation",
        "avatar",
        "mixed_reality",
        "mixed_reality_capture",
        "controller_support",
        "none",
    }
)

VALID_VIBELAB_CATEGORIES = frozenset({"game", "application"})
VALID_REPO_VISIBILITIES = frozenset({"public", "private"})
VALID_TECH_STACK_PRESETS = frozenset({"android_spatial", "unity", "ue", "godot"})
VALID_AI_TOOL_PRESETS = frozenset(
    {"Claude Code", "Codex CLI", "Cursor", "GitHub Copilot", "Trae CLI"}
)

GITHUB_REPO_URL_RE = re.compile(
    r"^https://github\.com/[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+(?:\.git)?$"
)
COMMIT_SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")
POSITIVE_INT_RE = re.compile(r"^[1-9][0-9]*$")
EMAIL_RE = re.compile(r"^[^@\s]+@[^@\s]+\.[^@\s]+$")

EXPECTED_VIBELAB_ASSETS: List[Tuple[str, Tuple[int, int], int]] = [
    ("icon_1024x1024.jpg", (1024, 1024), 4 * 1024 * 1024),
    ("poster_square_1024x1024.jpg", (1024, 1024), 5 * 1024 * 1024),
    ("poster_wide_2560x1440.jpg", (2560, 1440), 5 * 1024 * 1024),
    ("detail_01_lunar_eva_2560x1440.jpg", (2560, 1440), 5 * 1024 * 1024),
    ("detail_02_space_mailbox_2560x1440.jpg", (2560, 1440), 5 * 1024 * 1024),
    ("detail_03_cockpit_blackout_2560x1440.jpg", (2560, 1440), 5 * 1024 * 1024),
    ("detail_04_return_burn_2560x1440.jpg", (2560, 1440), 5 * 1024 * 1024),
]

FORBIDDEN_WIN64_INCLUDE_RE = re.compile(
    r'^\s*#\s*include\s*[<"]([^">]+)[">]', re.MULTILINE
)
FORBIDDEN_WIN64_HEADER_TOKENS = (
    "windows.h",
    "allowwindowsplatformtypes.h",
    "hidewindowsplatformtypes.h",
    "d3d12.h",
    "d3d11.h",
    "dxgi.h",
    "dxgi1_",
    "winsock",
    "dlss",
    "streamline",
    "nvngx",
)
FORBIDDEN_WIN64_BUILD_MODULES = frozenset(
    {
        "DLSS",
        "DLSSBlueprint",
        "DLSSMoviePipelineSupport",
        "NIS",
        "StreamlineCore",
        "StreamlineDLSSG",
        "StreamlineDeepDVC",
        "StreamlineReflex",
        "D3D12RHI",
        "D3D11RHI",
    }
)


# ==============================================================================
# Result Tracking Helpers
# ==============================================================================


@dataclass
class CheckResult:
    check_id: str
    section: str
    description: str
    passed: bool
    detail: str
    warnings: List[str] = field(default_factory=list)
    metrics: Dict[str, Any] = field(default_factory=dict)

    def to_dict(self) -> Dict[str, Any]:
        return {
            "id": self.check_id,
            "section": self.section,
            "description": self.description,
            "status": "PASS" if self.passed else "FAIL",
            "detail": self.detail,
            "warnings": self.warnings,
            "metrics": self.metrics,
        }


def run_cmd(
    args: Sequence[str],
    cwd: Optional[Path] = None,
    timeout: int = 30,
) -> Tuple[int, str, str]:
    try:
        proc = subprocess.run(
            list(args),
            cwd=str(cwd) if cwd else None,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False,
        )
        return proc.returncode, proc.stdout, proc.stderr
    except FileNotFoundError as exc:
        return 127, "", str(exc)
    except subprocess.TimeoutExpired as exc:
        return 124, exc.stdout or "", f"Command timed out after {timeout}s"


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


# ==============================================================================
# Zero-Dependency YAML Subset Parser (Supports vibelab.yaml full syntax)
# ==============================================================================


class SimpleYAMLParseError(ValueError):
    """Raised when a YAML construct cannot be parsed."""


def _strip_inline_yaml_comment(raw: str) -> str:
    in_single = False
    in_double = False
    i = 0
    while i < len(raw):
        ch = raw[i]
        if ch == "'" and not in_double:
            if in_single and i + 1 < len(raw) and raw[i + 1] == "'":
                i += 2
                continue
            in_single = not in_single
        elif ch == '"' and not in_single:
            if ch == '"' and (i == 0 or raw[i - 1] != "\\"):
                in_double = not in_double
        elif ch == "#" and not in_single and not in_double:
            if i == 0 or raw[i - 1] in (" ", "\t"):
                return raw[:i].rstrip()
        i += 1
    return raw.rstrip()


def _parse_yaml_scalar(raw: str) -> Any:
    val = _strip_inline_yaml_comment(raw).strip()
    if val == "":
        return ""
    if val == "[]":
        return []
    if val == "{}":
        return {}
    if val.startswith("[") and val.endswith("]"):
        inner = val[1:-1].strip()
        if not inner:
            return []
        return [_parse_yaml_scalar(part) for part in inner.split(",")]
    if len(val) >= 2 and val[0] == "'" and val[-1] == "'":
        return val[1:-1].replace("''", "'")
    if len(val) >= 2 and val[0] == '"' and val[-1] == '"':
        inner = val[1:-1]
        inner = (
            inner.replace('\\"', '"')
            .replace("\\n", "\n")
            .replace("\\t", "\t")
            .replace("\\\\", "\\")
        )
        return inner
    lower = val.lower()
    if lower in ("null", "~"):
        return None
    if lower == "true":
        return True
    if lower == "false":
        return False
    return val


def parse_simple_yaml(text: str) -> Dict[str, Any]:
    """
    Pure-stdlib YAML parser supporting:
      - nested mappings
      - block sequences (`- item`, `- key: val`)
      - inline empty collections (`[]`, `{}`)
      - folded (`>`, `>-`, `>+`) and literal (`|`, `|-`, `|+`) block scalars
      - single/double quoted and plain scalars + comments
    """
    raw_lines = text.splitlines()
    n = len(raw_lines)

    def _next_significant(idx: int) -> int:
        while idx < n:
            stripped = raw_lines[idx].strip()
            if stripped == "" or stripped.startswith("#"):
                idx += 1
                continue
            return idx
        return n

    def _indent_of(line: str) -> int:
        expanded = line.expandtabs(2)
        return len(expanded) - len(expanded.lstrip(" "))

    def _parse_block_scalar(start_idx: int, parent_indent: int, indicator: str) -> Tuple[str, int]:
        style = indicator[0]  # '>' or '|'
        chomp = indicator[1] if len(indicator) > 1 and indicator[1] in ("-", "+") else ""
        collected: List[str] = []
        block_indent: Optional[int] = None
        i = start_idx
        while i < n:
            line = raw_lines[i]
            if line.strip() == "":
                collected.append("")
                i += 1
                continue
            ind = _indent_of(line)
            if ind <= parent_indent:
                break
            if block_indent is None:
                block_indent = ind
            if ind < block_indent:
                break
            collected.append(line[block_indent:])
            i += 1

        # Separate trailing blank lines for chomping
        trailing_blanks = 0
        while collected and collected[-1] == "":
            collected.pop()
            trailing_blanks += 1

        if style == "|":
            body = "\n".join(collected)
        else:
            # Folded scalar: join non-empty adjacent lines with space; preserve blank lines as paragraphs
            paragraphs: List[str] = []
            buf: List[str] = []
            for ln in collected:
                if ln == "":
                    if buf:
                        paragraphs.append(" ".join(buf))
                        buf = []
                    paragraphs.append("")
                else:
                    buf.append(ln)
            if buf:
                paragraphs.append(" ".join(buf))
            body = "\n".join(paragraphs)

        if chomp == "-":
            return body, i
        if chomp == "+":
            return body + ("\n" * (1 + trailing_blanks)), i
        return (body + "\n") if body else "", i

    def _parse_node(idx: int, min_indent: int) -> Tuple[Any, int]:
        idx = _next_significant(idx)
        if idx >= n:
            return {}, idx
        first_line = raw_lines[idx]
        base_indent = _indent_of(first_line)
        if base_indent < min_indent:
            return {}, idx
        stripped = first_line.strip()
        if stripped.startswith("- ") or stripped == "-":
            return _parse_seq(idx, base_indent)
        return _parse_map(idx, base_indent)

    def _parse_seq(idx: int, seq_indent: int) -> Tuple[List[Any], int]:
        items: List[Any] = []
        while True:
            idx = _next_significant(idx)
            if idx >= n:
                break
            line = raw_lines[idx]
            ind = _indent_of(line)
            if ind < seq_indent:
                break
            if ind > seq_indent:
                raise SimpleYAMLParseError(
                    f"Unexpected indentation at line {idx + 1}: {line!r}"
                )
            stripped = line[ind:]
            if not (stripped.startswith("- ") or stripped == "-"):
                break
            rest = stripped[1:].strip()
            idx += 1
            if rest == "":
                val, idx = _parse_node(idx, seq_indent + 1)
                items.append(val)
            elif rest in (">", ">-", ">+", "|", "|-", "|+"):
                val, idx = _parse_block_scalar(idx, seq_indent, rest)
                items.append(val)
            elif ":" in rest and not (rest.startswith("'") or rest.startswith('"')):
                # Inline mapping item in sequence (e.g. "- file: assets/demo.mp4")
                k, v_raw = rest.split(":", 1)
                k = k.strip()
                v_raw = v_raw.strip()
                item_map: Dict[str, Any] = {}
                if v_raw in (">", ">-", ">+", "|", "|-", "|+"):
                    item_map[k], idx = _parse_block_scalar(idx, seq_indent + 2, v_raw)
                elif v_raw == "":
                    item_map[k], idx = _parse_node(idx, seq_indent + 2)
                else:
                    item_map[k] = _parse_yaml_scalar(v_raw)
                # Read additional keys belonging to this sequence dict item
                nxt = _next_significant(idx)
                if nxt < n and _indent_of(raw_lines[nxt]) > seq_indent:
                    extra, idx = _parse_map(nxt, _indent_of(raw_lines[nxt]))
                    item_map.update(extra)
                items.append(item_map)
            else:
                items.append(_parse_yaml_scalar(rest))
        return items, idx

    def _parse_map(idx: int, map_indent: int) -> Tuple[Dict[str, Any], int]:
        mapping: Dict[str, Any] = {}
        while True:
            idx = _next_significant(idx)
            if idx >= n:
                break
            line = raw_lines[idx]
            ind = _indent_of(line)
            if ind < map_indent:
                break
            if ind > map_indent:
                raise SimpleYAMLParseError(
                    f"Unexpected indentation at line {idx + 1}: {line!r}"
                )
            stripped = line[ind:]
            if stripped.startswith("- "):
                break
            if ":" not in stripped:
                raise SimpleYAMLParseError(
                    f"Expected 'key: value' mapping entry at line {idx + 1}: {line!r}"
                )
            key, val_part = stripped.split(":", 1)
            key = key.strip().strip("'\"")
            val_raw = _strip_inline_yaml_comment(val_part).strip()
            idx += 1
            if val_raw in (">", ">-", ">+", "|", "|-", "|+"):
                val, idx = _parse_block_scalar(idx, map_indent, val_raw)
                mapping[key] = val
            elif val_raw == "":
                nxt = _next_significant(idx)
                if nxt < n and _indent_of(raw_lines[nxt]) > map_indent:
                    val, idx = _parse_node(nxt, map_indent + 1)
                    mapping[key] = val
                else:
                    mapping[key] = ""
            else:
                mapping[key] = _parse_yaml_scalar(val_raw)
        return mapping, idx

    root, _ = _parse_node(0, 0)
    if not isinstance(root, dict):
        raise SimpleYAMLParseError("Top-level YAML document must be a mapping.")
    return root


# ==============================================================================
# 1. vibelab.yaml Schema & PICO CLI Validation
# ==============================================================================


def check_vibelab_yaml(repo_root: Path) -> Tuple[List[CheckResult], Dict[str, Any]]:
    results: List[CheckResult] = []
    meta: Dict[str, Any] = {}
    yaml_path = repo_root / "vibelab.yaml"

    if not yaml_path.is_file():
        results.append(
            CheckResult(
                "vibelab.file_exists",
                "1_vibelab_yaml",
                "vibelab.yaml exists at repository root",
                False,
                f"Missing required file: {yaml_path}",
            )
        )
        return results, meta

    try:
        raw_text = yaml_path.read_text(encoding="utf-8")
        doc = parse_simple_yaml(raw_text)
    except Exception as exc:
        results.append(
            CheckResult(
                "vibelab.parse",
                "1_vibelab_yaml",
                "Parse vibelab.yaml with zero-dependency stdlib parser",
                False,
                f"Failed to parse vibelab.yaml: {exc}",
            )
        )
        return results, meta

    results.append(
        CheckResult(
            "vibelab.parse",
            "1_vibelab_yaml",
            "Parse vibelab.yaml with zero-dependency stdlib parser",
            True,
            f"Parsed top-level sections: {sorted(doc.keys())}",
            metrics={"top_level_keys": sorted(doc.keys()), "bytes": len(raw_text.encode("utf-8"))},
        )
    )

    app = doc.get("app") if isinstance(doc.get("app"), dict) else {}
    version = doc.get("version") if isinstance(doc.get("version"), dict) else {}
    build = doc.get("build") if isinstance(doc.get("build"), dict) else {}

    # Required top-level sections
    missing_sections = [k for k in ("app", "version", "build") if not isinstance(doc.get(k), dict)]
    results.append(
        CheckResult(
            "vibelab.sections",
            "1_vibelab_yaml",
            "Required top-level sections (`app`, `version`, `build`) present",
            len(missing_sections) == 0,
            "All 3 required sections present" if not missing_sections else f"Missing sections: {missing_sections}",
        )
    )

    # app.id (optional positive integer)
    if "id" in app and str(app["id"]).strip() != "":
        id_str = str(app["id"]).strip()
        ok_id = bool(POSITIVE_INT_RE.match(id_str))
        results.append(
            CheckResult(
                "vibelab.app.id",
                "1_vibelab_yaml",
                "Optional app.id is a positive decimal integer",
                ok_id,
                f"app.id={id_str!r}",
            )
        )

    # app.name (1..50 chars)
    name = str(app.get("name", "")).strip()
    ok_name = 1 <= len(name) <= 50
    results.append(
        CheckResult(
            "vibelab.app.name",
            "1_vibelab_yaml",
            "app.name trimmed length in [1, 50]",
            ok_name,
            f"name={name!r} (len={len(name)}/50)",
            metrics={"value": name, "length": len(name), "max_length": 50},
        )
    )

    # app.slogan (1..80 chars)
    slogan = str(app.get("slogan", "")).strip()
    ok_slogan = 1 <= len(slogan) <= 80
    results.append(
        CheckResult(
            "vibelab.app.slogan",
            "1_vibelab_yaml",
            "app.slogan trimmed length in [1, 80]",
            ok_slogan,
            f"len={len(slogan)}/80",
            metrics={"length": len(slogan), "max_length": 80},
        )
    )

    # app.description (1..1000 chars + exact prefix)
    desc_raw = str(app.get("description", ""))
    desc = desc_raw.strip()
    has_prefix = desc_raw.startswith(MANDATORY_DESCRIPTION_PREFIX)
    ok_desc_len = 1 <= len(desc) <= 1000
    results.append(
        CheckResult(
            "vibelab.app.description",
            "1_vibelab_yaml",
            f"app.description length in [1, 1000] AND exact prefix `{MANDATORY_DESCRIPTION_PREFIX}`",
            ok_desc_len and has_prefix,
            f"len={len(desc)}/1000, exact_prefix={has_prefix}",
            metrics={
                "length": len(desc),
                "max_length": 1000,
                "starts_with_mandatory_prefix": has_prefix,
            },
        )
    )

    # app.tags (exactly 1 valid server key)
    tags_raw = app.get("tags")
    tags_list = [str(t).strip() for t in tags_raw] if isinstance(tags_raw, list) else []
    unique_tags = list(dict.fromkeys(t for t in tags_list if t))
    ok_tags = len(unique_tags) == 1 and unique_tags[0] in VALID_VIBELAB_SERVER_TAGS
    tag_warnings: List[str] = []
    if ok_tags and unique_tags[0] == "vibelab_server_all_apps_type_other":
        tag_warnings.append("Tag uses fallback `other` key; specific category preferred.")
    results.append(
        CheckResult(
            "vibelab.app.tags",
            "1_vibelab_yaml",
            "app.tags has exactly 1 valid Vibe Lab server preset key",
            ok_tags,
            f"tags={unique_tags}",
            warnings=tag_warnings,
            metrics={"tags": unique_tags},
        )
    )

    # app.category
    category = str(app.get("category", "")).strip()
    results.append(
        CheckResult(
            "vibelab.app.category",
            "1_vibelab_yaml",
            "app.category in {'game', 'application'}",
            category in VALID_VIBELAB_CATEGORIES,
            f"category={category!r}",
            metrics={"category": category},
        )
    )

    # app asset references (icon, landscape, detail_images, videos)
    icon_ref = str(app.get("icon", "")).strip()
    landscape_ref = str(app.get("landscape", "")).strip()
    detail_refs = app.get("detail_images") if isinstance(app.get("detail_images"), list) else []
    videos_refs = app.get("videos", [])
    videos_ok = isinstance(videos_refs, list) and len(videos_refs) <= 3

    missing_refs: List[str] = []
    for label, ref in [("icon", icon_ref), ("landscape", landscape_ref)]:
        if not ref:
            missing_refs.append(f"{label}:<empty>")
        elif not ref.startswith("uri:") and not (repo_root / ref).is_file():
            missing_refs.append(f"{label}:{ref}")
    for idx, ref in enumerate(detail_refs):
        r = str(ref).strip()
        if not r:
            missing_refs.append(f"detail_images[{idx}]:<empty>")
        elif not r.startswith("uri:") and not (repo_root / r).is_file():
            missing_refs.append(f"detail_images[{idx}]:{r}")

    detail_count_ok = 1 <= len(detail_refs) <= 7
    results.append(
        CheckResult(
            "vibelab.app.asset_refs",
            "1_vibelab_yaml",
            "app.icon, app.landscape, app.detail_images (1-7), app.videos (0-3) valid & exist",
            detail_count_ok and videos_ok and len(missing_refs) == 0,
            f"icon={icon_ref}, landscape={landscape_ref}, detail_images={len(detail_refs)}, videos={len(videos_refs) if isinstance(videos_refs, list) else 'INVALID'}"
            + (f", missing={missing_refs}" if missing_refs else ""),
            metrics={
                "icon": icon_ref,
                "landscape": landscape_ref,
                "detail_images": [str(x) for x in detail_refs],
                "videos_count": len(videos_refs) if isinstance(videos_refs, list) else -1,
            },
        )
    )

    # version.name, version.notes, optional review_notes / contact_email
    v_name = str(version.get("name", "")).strip()
    v_notes = str(version.get("notes", "")).strip()
    v_review = str(version.get("review_notes", "")).strip() if "review_notes" in version else ""
    v_email = str(version.get("contact_email", "")).strip() if "contact_email" in version else ""
    ok_version = (
        1 <= len(v_name) <= 50
        and 1 <= len(v_notes) <= 1000
        and len(v_review) <= 1000
        and (v_email == "" or (EMAIL_RE.match(v_email) and len(v_email.encode("utf-8")) <= 155))
    )
    results.append(
        CheckResult(
            "vibelab.version",
            "1_vibelab_yaml",
            "version.name (<=50), version.notes (<=1000), optional review_notes (<=1000)",
            ok_version,
            f"version={v_name!r} (len={len(v_name)}/50), notes_len={len(v_notes)}/1000, review_notes_len={len(v_review)}/1000",
            metrics={
                "version_name": v_name,
                "notes_length": len(v_notes),
                "review_notes_length": len(v_review),
            },
        )
    )

    # build.repo_url regex & repo_visibility & commit_sha
    repo_url = str(build.get("repo_url", "")).strip()
    repo_vis = str(build.get("repo_visibility", "")).strip()
    commit_sha = str(build.get("commit_sha", "")).strip()
    ok_repo_url = bool(GITHUB_REPO_URL_RE.match(repo_url))
    ok_repo_vis = repo_vis in VALID_REPO_VISIBILITIES
    ok_sha = True
    if commit_sha:
        ok_sha = bool(COMMIT_SHA_RE.match(commit_sha)) and set(commit_sha) != {"0"}
    results.append(
        CheckResult(
            "vibelab.build.repo",
            "1_vibelab_yaml",
            "build.repo_url matches GitHub regex, valid visibility & optional commit_sha",
            ok_repo_url and ok_repo_vis and ok_sha,
            f"repo_url={repo_url}, visibility={repo_vis}, commit_sha={commit_sha or '<omitted -> git HEAD>'}",
            metrics={"repo_url": repo_url, "repo_visibility": repo_vis, "commit_sha": commit_sha or None},
        )
    )

    # build.tech_stack, ai_tool, ai_model, teammates
    tech_stack = str(build.get("tech_stack", "")).strip()
    ai_tool = str(build.get("ai_tool", "")).strip()
    ai_model = str(build.get("ai_model", "")).strip()
    teammates = build.get("teammates", [])
    ok_stack = (tech_stack in VALID_TECH_STACK_PRESETS) or (1 <= len(tech_stack) <= 20)
    ok_ai_tool = (ai_tool in VALID_AI_TOOL_PRESETS) or (1 <= len(ai_tool) <= 20)
    ok_ai_model = len(ai_model) >= 1
    ok_teammates = (
        isinstance(teammates, list)
        and len(teammates) <= 3
        and len(set(str(t).strip() for t in teammates)) == len(teammates)
        and all(1 <= len(str(t).strip()) <= 20 for t in teammates)
    )
    results.append(
        CheckResult(
            "vibelab.build.toolchain",
            "1_vibelab_yaml",
            "build.tech_stack, ai_tool (<=20), ai_model (non-empty), teammates (0-3 unique <=20)",
            ok_stack and ok_ai_tool and ok_ai_model and ok_teammates,
            f"tech_stack={tech_stack!r}, ai_tool={ai_tool!r}, ai_model={ai_model!r}, teammates={teammates}",
            metrics={
                "tech_stack": tech_stack,
                "ai_tool": ai_tool,
                "ai_model": ai_model,
                "teammates_count": len(teammates) if isinstance(teammates, list) else -1,
            },
        )
    )

    # build.features (at least 1 valid key; `none` mutually exclusive)
    features_raw = build.get("features")
    features = [str(x).strip() for x in features_raw] if isinstance(features_raw, list) else []
    invalid_feats = [f for f in features if f not in VALID_VIBELAB_FEATURES]
    none_conflict = ("none" in features) and (len(set(features)) > 1)
    ok_features = len(features) >= 1 and len(invalid_feats) == 0 and not none_conflict
    results.append(
        CheckResult(
            "vibelab.build.features",
            "1_vibelab_yaml",
            "build.features non-empty with valid server keys and no `none` conflict",
            ok_features,
            f"features={features}"
            + (f", invalid={invalid_feats}" if invalid_feats else "")
            + (", conflict=`none` combined with other features" if none_conflict else ""),
            metrics={"features": features},
        )
    )

    # PICO CLI read-only toolchain readiness probe
    pico_bin = shutil.which("pico-cli")
    if pico_bin:
        rc_v, out_v, err_v = run_cmd([pico_bin, "--version"], cwd=repo_root)
        rc_t, out_t, err_t = run_cmd([pico_bin, "tool", "list", "--format", "json"], cwd=repo_root)
        release_ready = False
        release_version = None
        region = None
        if rc_t == 0:
            try:
                tool_json = json.loads(out_t)
                data = tool_json.get("data", {})
                region = data.get("region")
                for t in data.get("tools", []):
                    if t.get("toolId") == "pico-release":
                        release_ready = t.get("status") == "ready"
                        release_version = t.get("version")
            except Exception:
                pass
        meta["pico_cli_version"] = out_v.strip()
        meta["pico_release_version"] = release_version
        meta["pico_region"] = region
        results.append(
            CheckResult(
                "vibelab.pico_cli_readiness",
                "1_vibelab_yaml",
                "Read-only `pico-cli` & managed `pico-release` CLI availability check",
                rc_v == 0 and rc_t == 0 and release_ready,
                f"pico-cli={out_v.strip()}, region={region}, pico-release={release_version}, ready={release_ready}",
                metrics={
                    "pico_cli_version": out_v.strip(),
                    "region": region,
                    "pico_release_version": release_version,
                    "release_ready": release_ready,
                },
            )
        )
    else:
        results.append(
            CheckResult(
                "vibelab.pico_cli_readiness",
                "1_vibelab_yaml",
                "Read-only `pico-cli` & managed `pico-release` CLI availability check",
                False,
                "pico-cli not found on PATH",
            )
        )

    meta["parsed_summary"] = {
        "app_name": name,
        "slogan_len": len(slogan),
        "description_len": len(desc),
        "tags": unique_tags,
        "features": features,
        "repo_url": repo_url,
    }
    return results, meta


# ==============================================================================
# 2. Vibe Lab Visual Assets Validation (`assets/` & `vibelab/assets/`)
# ==============================================================================


def inspect_image_sips(path: Path) -> Tuple[Optional[str], Optional[int], Optional[int], str]:
    sips_bin = shutil.which("sips")
    if not sips_bin:
        return None, None, None, "sips binary not found on PATH"
    rc, out, err = run_cmd([sips_bin, "-g", "format", "-g", "pixelWidth", "-g", "pixelHeight", str(path)])
    if rc != 0:
        return None, None, None, f"sips exited {rc}: {err.strip()}"
    fmt = None
    width = None
    height = None
    for line in out.splitlines():
        if ":" not in line:
            continue
        k, v = line.split(":", 1)
        k = k.strip()
        v = v.strip()
        if k == "format":
            fmt = v.lower()
        elif k == "pixelWidth":
            width = int(v)
        elif k == "pixelHeight":
            height = int(v)
    return fmt, width, height, ""


def check_vibelab_assets(repo_root: Path) -> Tuple[List[CheckResult], Dict[str, Any]]:
    results: List[CheckResult] = []
    asset_records: Dict[str, Dict[str, Any]] = {}
    hashes_by_dir: Dict[str, Dict[str, str]] = {"assets": {}, "vibelab/assets": {}}

    for rel_dir in ("assets", "vibelab/assets"):
        dir_path = repo_root / rel_dir
        for filename, expected_dims, max_bytes in EXPECTED_VIBELAB_ASSETS:
            fpath = dir_path / filename
            rel_key = f"{rel_dir}/{filename}"
            if not fpath.is_file():
                results.append(
                    CheckResult(
                        f"assets.{rel_dir.replace('/', '_')}.{filename}",
                        "2_vibelab_assets",
                        f"Validate {rel_key}",
                        False,
                        f"Missing required asset: {rel_key}",
                    )
                )
                continue

            size_bytes = fpath.stat().st_size
            raw_head = fpath.read_bytes()[:2]
            is_jpeg_magic = raw_head == b"\xff\xd8"
            fmt, w, h, sips_err = inspect_image_sips(fpath)
            digest = sha256_file(fpath)
            hashes_by_dir[rel_dir][filename] = digest

            ok_fmt = fmt == "jpeg" and is_jpeg_magic
            ok_dim = (w, h) == expected_dims
            ok_size = 0 < size_bytes <= max_bytes
            passed = ok_fmt and ok_dim and ok_size and not sips_err

            rec = {
                "path": rel_key,
                "format": fmt,
                "jpeg_magic_soi": is_jpeg_magic,
                "width": w,
                "height": h,
                "expected_width": expected_dims[0],
                "expected_height": expected_dims[1],
                "bytes": size_bytes,
                "max_bytes": max_bytes,
                "size_mb": round(size_bytes / (1024 * 1024), 3),
                "max_mb": round(max_bytes / (1024 * 1024), 1),
                "sha256": digest,
            }
            asset_records[rel_key] = rec

            detail = (
                f"format={fmt}, dim={w}x{h} (expected {expected_dims[0]}x{expected_dims[1]}), "
                f"bytes={size_bytes} ({rec['size_mb']:.3f}MB <= {rec['max_mb']:.0f}MB), "
                f"sha256={digest[:16]}..."
            )
            if sips_err:
                detail += f" | sips_err={sips_err}"

            results.append(
                CheckResult(
                    f"assets.{rel_dir.replace('/', '_')}.{filename}",
                    "2_vibelab_assets",
                    f"Validate {rel_key} (JPEG, {expected_dims[0]}x{expected_dims[1]}, <= {rec['max_mb']:.0f}MB)",
                    passed,
                    detail,
                    metrics=rec,
                )
            )

    # Verify SHA-256 byte-for-byte parity between assets/ and vibelab/assets/
    mismatches: List[str] = []
    for filename, _, _ in EXPECTED_VIBELAB_ASSETS:
        h1 = hashes_by_dir["assets"].get(filename)
        h2 = hashes_by_dir["vibelab/assets"].get(filename)
        if not h1 or not h2 or h1 != h2:
            mismatches.append(filename)

    results.append(
        CheckResult(
            "assets.mirror_sha256_parity",
            "2_vibelab_assets",
            "Byte-for-byte SHA-256 parity across all 7 assets in `assets/` and `vibelab/assets/`",
            len(mismatches) == 0,
            "All 7 pairs match identically by SHA-256" if not mismatches else f"Mismatched files: {mismatches}",
            metrics={"paired_count": len(EXPECTED_VIBELAB_ASSETS), "mismatches": mismatches},
        )
    )

    return results, {"assets": asset_records, "parity_mismatches": mismatches}


# ==============================================================================
# 3. UE 5.5 C++ / C# Static Audit (`ue_upgrade/Source/FarsideDriftCore/`)
# ==============================================================================


def strip_c_like_comments_and_check_balance(
    source: str, is_csharp: bool = False
) -> Tuple[str, Optional[str]]:
    """
    Single-pass C/C++/C# lexer that strips comments & string/char literals (preserving
    newlines) while verifying balanced `{}`, `()`, `[]` tokens in active code.
    """
    out: List[str] = []
    stack: List[Tuple[str, int]] = []
    matching = {"}": "{", ")": "(", "]": "["}
    n = len(source)
    i = 0
    line = 1

    while i < n:
        ch = source[i]
        nxt = source[i + 1] if i + 1 < n else ""

        if ch == "\n":
            line += 1
            out.append("\n")
            i += 1
            continue

        # Line comment //
        if ch == "/" and nxt == "/":
            i += 2
            while i < n and source[i] != "\n":
                i += 1
            continue

        # Block comment /* ... */
        if ch == "/" and nxt == "*":
            start_line = line
            i += 2
            closed = False
            while i + 1 < n:
                if source[i] == "\n":
                    line += 1
                    out.append("\n")
                if source[i] == "*" and source[i + 1] == "/":
                    i += 2
                    closed = True
                    break
                i += 1
            if not closed:
                return "".join(out), f"Unclosed block comment started at line {start_line}"
            continue

        # C# verbatim string @"..."
        if is_csharp and ch == "@" and nxt == '"':
            start_line = line
            i += 2
            out.append('""')
            closed = False
            while i < n:
                if source[i] == "\n":
                    line += 1
                    out.append("\n")
                if source[i] == '"':
                    if i + 1 < n and source[i + 1] == '"':
                        i += 2
                        continue
                    i += 1
                    closed = True
                    break
                i += 1
            if not closed:
                return "".join(out), f"Unclosed verbatim string started at line {start_line}"
            continue

        # C++ raw string R"delim(...)delim"
        if not is_csharp and ch == "R" and nxt == '"':
            m = re.match(r'R"([^\s()\\]{0,16})\(', source[i:])
            if m:
                start_line = line
                delim = m.group(1)
                end_tok = f"){delim}\""
                i += len(m.group(0))
                end_idx = source.find(end_tok, i)
                if end_idx == -1:
                    return "".join(out), f"Unclosed raw string literal started at line {start_line}"
                newlines = source[i:end_idx].count("\n")
                line += newlines
                out.append('""' + ("\n" * newlines))
                i = end_idx + len(end_tok)
                continue

        # Double-quoted string literal
        if ch == '"':
            start_line = line
            i += 1
            out.append('"')
            closed = False
            while i < n:
                c = source[i]
                if c == "\\":
                    if i + 1 < n and source[i + 1] == "\n":
                        line += 1
                        out.append("\n")
                    i += 2
                    continue
                if c == '"':
                    out.append('"')
                    i += 1
                    closed = True
                    break
                if c == "\n":
                    return "".join(out), f"Unclosed string literal at line {start_line}"
                out.append(c)
                i += 1
            if not closed:
                return "".join(out), f"Unclosed string literal at line {start_line}"
            continue

        # Single-quoted character literal
        if ch == "'":
            start_line = line
            i += 1
            out.append("''")
            closed = False
            while i < n:
                c = source[i]
                if c == "\\":
                    i += 2
                    continue
                if c == "'":
                    i += 1
                    closed = True
                    break
                if c == "\n":
                    return "".join(out), f"Unclosed char literal at line {start_line}"
                i += 1
            if not closed:
                return "".join(out), f"Unclosed char literal at line {start_line}"
            continue

        if ch in "{([":
            stack.append((ch, line))
        elif ch in "})]":
            if not stack or stack[-1][0] != matching[ch]:
                got = stack[-1] if stack else ("<empty>", 0)
                return (
                    "".join(out),
                    f"Mismatched closing '{ch}' at line {line} (top of stack: {got[0]!r} from line {got[1]})",
                )
            stack.pop()

        out.append(ch)
        i += 1

    if stack:
        top_ch, top_ln = stack[-1]
        return "".join(out), f"Unclosed '{top_ch}' opened at line {top_ln}"

    return "".join(out), None


def check_cpp_module(repo_root: Path) -> Tuple[List[CheckResult], Dict[str, Any]]:
    results: List[CheckResult] = []
    module_dir = repo_root / "ue_upgrade" / "Source" / "FarsideDriftCore"
    if not module_dir.is_dir():
        results.append(
            CheckResult(
                "cpp.module_exists",
                "3_cpp_core_module",
                "FarsideDriftCore source directory exists",
                False,
                f"Missing directory: {module_dir}",
            )
        )
        return results, {}

    files = sorted(
        p for p in module_dir.rglob("*") if p.is_file() and p.suffix.lower() in (".h", ".cpp", ".cs")
    )
    total_loc = 0
    file_reports: List[Dict[str, Any]] = []

    gen_h_failures: List[str] = []
    api_macro_failures: List[str] = []
    balance_failures: List[str] = []
    win64_failures: List[str] = []
    uht_headers_checked = 0
    exported_types_checked = 0

    for fpath in files:
        rel = fpath.relative_to(repo_root).as_posix()
        suffix = fpath.suffix.lower()
        try:
            text = fpath.read_text(encoding="utf-8")
        except UnicodeDecodeError as exc:
            balance_failures.append(f"{rel}: UTF-8 decode error: {exc}")
            continue

        loc = len(text.splitlines())
        total_loc += loc
        stripped, bal_err = strip_c_like_comments_and_check_balance(text, is_csharp=(suffix == ".cs"))
        if bal_err:
            balance_failures.append(f"{rel}: {bal_err}")

        # Win64-only header / module check
        if suffix in (".h", ".cpp"):
            includes = FORBIDDEN_WIN64_INCLUDE_RE.findall(stripped)
            for inc in includes:
                inc_low = inc.lower()
                for bad in FORBIDDEN_WIN64_HEADER_TOKENS:
                    if bad in inc_low:
                        win64_failures.append(f"{rel}: forbidden Win64 include `{inc}`")
        elif suffix == ".cs":
            # Check active string literals in .Build.cs for forbidden NVIDIA/D3D modules
            quoted_strings = re.findall(r'"([^"]+)"', stripped)
            for mod in quoted_strings:
                if mod in FORBIDDEN_WIN64_BUILD_MODULES:
                    win64_failures.append(f"{rel}: forbidden Win64-only module `{mod}`")

        # Header-specific checks: .generated.h last-include rule & FARSIDEDRIFTCORE_API
        header_info: Dict[str, Any] = {"file": rel, "loc": loc, "balance_ok": bal_err is None}
        if suffix == ".h":
            includes_in_order = FORBIDDEN_WIN64_INCLUDE_RE.findall(stripped)
            uses_uht = bool(
                re.search(
                    r"\b(?:UCLASS|USTRUCT|UENUM|UINTERFACE|GENERATED_BODY|GENERATED_USTRUCT_BODY)\s*\(",
                    stripped,
                )
            )
            header_info["uses_uht"] = uses_uht
            header_info["include_count"] = len(includes_in_order)

            if uses_uht:
                uht_headers_checked += 1
                expected_gen = f"{fpath.stem}.generated.h"
                if not includes_in_order:
                    gen_h_failures.append(f"{rel}: uses UHT macros but has no #include directives")
                elif includes_in_order[-1] != expected_gen:
                    gen_h_failures.append(
                        f"{rel}: last #include is `{includes_in_order[-1]}`, expected `{expected_gen}`"
                    )
                elif includes_in_order.count(expected_gen) != 1:
                    gen_h_failures.append(f"{rel}: duplicate `{expected_gen}` include")

            # Verify FARSIDEDRIFTCORE_API on all UCLASS / USTRUCT declarations (handling nested parens) & module class
            found_types: List[str] = []
            for m in re.finditer(r"\b(UCLASS|USTRUCT)\s*\(", stripped):
                kind = m.group(1)
                pos = m.end() - 1  # points to opening '('
                depth = 0
                end_pos = pos
                while end_pos < len(stripped):
                    ch = stripped[end_pos]
                    if ch == "(":
                        depth += 1
                    elif ch == ")":
                        depth -= 1
                        if depth == 0:
                            end_pos += 1
                            break
                    end_pos += 1
                decl_m = re.match(
                    r"\s*(class|struct)\s+([A-Za-z0-9_]+)(?:\s+([A-Za-z0-9_]+))?",
                    stripped[end_pos:],
                )
                if decl_m:
                    exported_types_checked += 1
                    kw, tok1, tok2 = decl_m.group(1), decl_m.group(2), decl_m.group(3)
                    if tok1 != "FARSIDEDRIFTCORE_API":
                        api_macro_failures.append(
                            f"{rel}: {kind} {kw} `{tok1}` missing `FARSIDEDRIFTCORE_API`"
                        )
                    else:
                        found_types.append(f"{kw} {tok2 or '<anon>'}")

            # Non-UCLASS module class check
            if fpath.name == "FarsideDriftCoreModule.h":
                if not re.search(r"\bclass\s+FARSIDEDRIFTCORE_API\s+FFarsideDriftCoreModule\b", stripped):
                    api_macro_failures.append(
                        f"{rel}: FFarsideDriftCoreModule missing `FARSIDEDRIFTCORE_API`"
                    )
                else:
                    exported_types_checked += 1
                    found_types.append("class FFarsideDriftCoreModule")
            header_info["exported_types"] = found_types

        file_reports.append(header_info)

    results.append(
        CheckResult(
            "cpp.file_inventory",
            "3_cpp_core_module",
            "FarsideDriftCore contains complete C++/C# source tree (>=20 files + Build.cs)",
            len(files) >= 20 and (module_dir / "FarsideDriftCore.Build.cs").is_file(),
            f"Found {len(files)} files ({total_loc} total LOC)",
            metrics={"file_count": len(files), "total_loc": total_loc},
        )
    )
    results.append(
        CheckResult(
            "cpp.generated_h_last_include",
            "3_cpp_core_module",
            "`.generated.h` is the last `#include` in every UHT header",
            len(gen_h_failures) == 0 and uht_headers_checked > 0,
            f"Checked {uht_headers_checked} UHT headers; 0 violations"
            if not gen_h_failures
            else "; ".join(gen_h_failures),
            metrics={"uht_headers_checked": uht_headers_checked, "failures": gen_h_failures},
        )
    )
    results.append(
        CheckResult(
            "cpp.api_export_macros",
            "3_cpp_core_module",
            "All UCLASS / USTRUCT / Module declarations carry `FARSIDEDRIFTCORE_API`",
            len(api_macro_failures) == 0 and exported_types_checked > 0,
            f"Checked {exported_types_checked} exported types; 0 violations"
            if not api_macro_failures
            else "; ".join(api_macro_failures),
            metrics={"exported_types_checked": exported_types_checked, "failures": api_macro_failures},
        )
    )
    results.append(
        CheckResult(
            "cpp.balanced_delimiters",
            "3_cpp_core_module",
            "Balanced `{}` / `()` / `[]` and valid UTF-8 across all `.h`/`.cpp`/`.cs` files",
            len(balance_failures) == 0,
            f"All {len(files)} files balanced and valid UTF-8"
            if not balance_failures
            else "; ".join(balance_failures),
            metrics={"files_checked": len(files), "failures": balance_failures},
        )
    )
    results.append(
        CheckResult(
            "cpp.zero_win64_only_headers",
            "3_cpp_core_module",
            "Zero Win64-only headers (`Windows.h`, `d3d12.h`, `dlss`, `streamline`) or modules",
            len(win64_failures) == 0,
            f"Scanned {len(files)} files (comment-stripped); 0 Win64-only headers/modules"
            if not win64_failures
            else "; ".join(win64_failures),
            metrics={"files_checked": len(files), "failures": win64_failures},
        )
    )

    # 3B. Wave 2 UE Shaders (.usf) & Unity Spatial Companion (.cs / .shader) static checks
    usf_dir = repo_root / "ue_upgrade" / "Shaders"
    usf_files = sorted(usf_dir.glob("*.usf")) if usf_dir.is_dir() else []
    usf_failures: List[str] = []
    for uf in usf_files:
        rel = uf.relative_to(repo_root).as_posix()
        try:
            utxt = uf.read_text(encoding="utf-8")
        except UnicodeDecodeError as exc:
            usf_failures.append(f"{rel}: UTF-8 error: {exc}")
            continue
        _, berr = strip_c_like_comments_and_check_balance(utxt, is_csharp=False)
        if berr:
            usf_failures.append(f"{rel}: {berr}")
    if usf_files:
        results.append(
            CheckResult(
                "cpp.ue_usf_shaders_balance",
                "3_cpp_core_module",
                "UE 5.5 custom HLSL `.usf` shaders valid UTF-8 and balanced delimiters",
                len(usf_failures) == 0,
                f"Checked {len(usf_files)} `.usf` shaders; 0 errors"
                if not usf_failures
                else "; ".join(usf_failures),
                metrics={"files": [p.relative_to(repo_root).as_posix() for p in usf_files], "failures": usf_failures},
            )
        )

    unity_dir = repo_root / "companion_unity_spatial"
    unity_files = (
        sorted(p for p in unity_dir.rglob("*") if p.is_file() and p.suffix.lower() in (".cs", ".shader"))
        if unity_dir.is_dir()
        else []
    )
    unity_failures: List[str] = []
    for uf in unity_files:
        rel = uf.relative_to(repo_root).as_posix()
        is_cs = uf.suffix.lower() == ".cs"
        try:
            utxt = uf.read_text(encoding="utf-8")
        except UnicodeDecodeError as exc:
            unity_failures.append(f"{rel}: UTF-8 error: {exc}")
            continue
        stripped_u, berr = strip_c_like_comments_and_check_balance(utxt, is_csharp=is_cs)
        if berr:
            unity_failures.append(f"{rel}: {berr}")
        # Guard against CS0104 ambiguity when both UnityEngine.XR and UnityEngine.InputSystem are imported
        if is_cs and "using UnityEngine.XR;" in stripped_u and "using UnityEngine.InputSystem;" in stripped_u:
            for ambig in ("InputDevice", "CommonUsages"):
                for m_amb in re.finditer(rf"(?<![.\w]){ambig}\b", stripped_u):
                    line_start = stripped_u.rfind("\n", 0, m_amb.start()) + 1
                    line_end = stripped_u.find("\n", m_amb.end())
                    line_txt = stripped_u[line_start : (line_end if line_end != -1 else len(stripped_u))]
                    if line_txt.strip().startswith("using "):
                        continue
                    ln = stripped_u.count("\n", 0, m_amb.start()) + 1
                    unity_failures.append(
                        f"{rel}:{ln}: unqualified `{ambig}` triggers CS0104 with UnityEngine.XR + UnityEngine.InputSystem"
                    )
    if unity_files:
        results.append(
            CheckResult(
                "cpp.unity_companion_syntax_and_namespaces",
                "3_cpp_core_module",
                "Unity Spatial Companion `.cs` & `.shader` balanced with zero XR/InputSystem CS0104 ambiguity",
                len(unity_failures) == 0,
                f"Checked {len(unity_files)} Unity files (.cs/.shader); 0 balance or CS0104 errors"
                if not unity_failures
                else "; ".join(unity_failures),
                metrics={"files": [p.relative_to(repo_root).as_posix() for p in unity_files], "failures": unity_failures},
            )
        )

    return results, {"file_count": len(files), "total_loc": total_loc, "files": file_reports}


# ==============================================================================
# 4. Scripts Validation (Python, JS/MJS, PowerShell)
# ==============================================================================


def analyze_powershell_script(source: str) -> Tuple[str, Optional[str]]:
    """
    PowerShell tokenizer verifying balanced quotes (single, double, here-strings),
    block comments `<# ... #>`, and balanced `{}`, `()`, `[]` outside comments and
    string literals. Returns (active_code_without_comments, error_or_None).
    """
    n = len(source)
    i = 0
    line = 1
    out: List[str] = []
    stack: List[Tuple[str, int]] = []
    matching = {"}": "{", ")": "(", "]": "["}

    def _scan_double_string(idx: int, ln: int) -> Tuple[int, int, Optional[str]]:
        start_ln = ln
        idx += 1  # consume opening "
        while idx < n:
            c = source[idx]
            if c == "`":
                if idx + 1 < n and source[idx + 1] == "\n":
                    ln += 1
                idx += 2
                continue
            if c == '"':
                if idx + 1 < n and source[idx + 1] == '"':
                    idx += 2
                    continue
                return idx + 1, ln, None
            if c == "$" and idx + 1 < n and source[idx + 1] == "(":
                # Subexpression $(...) inside double-quoted string
                idx, ln, sub_err = _scan_subexpr(idx + 2, ln)
                if sub_err:
                    return idx, ln, sub_err
                continue
            if c == "\n":
                ln += 1
            idx += 1
        return idx, ln, f"Unclosed double-quoted string opened at line {start_ln}"

    def _scan_single_string(idx: int, ln: int) -> Tuple[int, int, Optional[str]]:
        start_ln = ln
        idx += 1  # consume opening '
        while idx < n:
            c = source[idx]
            if c == "'":
                if idx + 1 < n and source[idx + 1] == "'":
                    idx += 2
                    continue
                return idx + 1, ln, None
            if c == "\n":
                ln += 1
            idx += 1
        return idx, ln, f"Unclosed single-quoted string opened at line {start_ln}"

    def _scan_subexpr(idx: int, ln: int) -> Tuple[int, int, Optional[str]]:
        start_ln = ln
        depth = 1
        while idx < n and depth > 0:
            c = source[idx]
            if c == '"':
                idx, ln, err = _scan_double_string(idx, ln)
                if err:
                    return idx, ln, err
                continue
            if c == "'":
                idx, ln, err = _scan_single_string(idx, ln)
                if err:
                    return idx, ln, err
                continue
            if c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
            elif c == "\n":
                ln += 1
            idx += 1
        if depth != 0:
            return idx, ln, f"Unclosed $(...) subexpression opened at line {start_ln}"
        return idx, ln, None

    while i < n:
        ch = source[i]
        nxt = source[i + 1] if i + 1 < n else ""

        if ch == "\n":
            line += 1
            out.append("\n")
            i += 1
            continue

        # Block comment <# ... #>
        if ch == "<" and nxt == "#":
            start_ln = line
            i += 2
            closed = False
            while i + 1 < n:
                if source[i] == "\n":
                    line += 1
                    out.append("\n")
                if source[i] == "#" and source[i + 1] == ">":
                    i += 2
                    closed = True
                    break
                i += 1
            if not closed:
                return "".join(out), f"Unclosed PowerShell block comment <# opened at line {start_ln}"
            continue

        # Line comment #
        if ch == "#":
            while i < n and source[i] != "\n":
                i += 1
            continue

        # Here-strings @" ... \n"@ or @' ... \n'@
        if ch == "@" and nxt in ('"', "'"):
            quote = nxt
            rest_of_line_end = source.find("\n", i + 2)
            if rest_of_line_end != -1 and source[i + 2 : rest_of_line_end].strip() == "":
                start_ln = line
                i = rest_of_line_end + 1
                line += 1
                out.append('""\n')
                closed = False
                while i < n:
                    nl_idx = source.find("\n", i)
                    seg_end = nl_idx if nl_idx != -1 else n
                    seg = source[i:seg_end].rstrip("\r")
                    # PowerShell here-string terminates at column 0 with `"@` or `'@`
                    # and may be followed by pipeline/operators on the same line (e.g. `"@ | Set-Content ...`).
                    if seg.startswith(f"{quote}@"):
                        i = i + 2
                        closed = True
                        break
                    out.append("\n")
                    if nl_idx == -1:
                        i = n
                        break
                    i = nl_idx + 1
                    line += 1
                if not closed:
                    return "".join(out), f"Unclosed here-string @{quote} opened at line {start_ln}"
                continue

        # Double-quoted string
        if ch == '"':
            old_i = i
            i, line, err = _scan_double_string(i, line)
            if err:
                return "".join(out), err
            out.append(source[old_i:i])
            continue

        # Single-quoted string
        if ch == "'":
            old_i = i
            i, line, err = _scan_single_string(i, line)
            if err:
                return "".join(out), err
            out.append(source[old_i:i])
            continue

        # Backtick escape outside string
        if ch == "`":
            if i + 1 < n and source[i + 1] == "\n":
                line += 1
                out.append("\n")
            i += 2
            continue

        if ch in "{([":
            stack.append((ch, line))
        elif ch in "})]":
            if not stack or stack[-1][0] != matching[ch]:
                got = stack[-1] if stack else ("<empty>", 0)
                return (
                    "".join(out),
                    f"Mismatched closing '{ch}' at line {line} (top: {got[0]!r} from line {got[1]})",
                )
            stack.pop()

        out.append(ch)
        i += 1

    if stack:
        top_ch, top_ln = stack[-1]
        return "".join(out), f"Unclosed '{top_ch}' opened at line {top_ln}"

    return "".join(out), None


def check_ps1_f_drive_readonly(rel: str, active_code: str) -> List[str]:
    """
    Verify no destructive/write command targets F:\\ or $Original* variables,
    and scripts referencing F:\\ enforce read-only safety guards.
    """
    violations: List[str] = []
    log_only_re = re.compile(
        r"^\s*(?:Write-Host|Write-Info|Write-Ok|Write-Step|Write-Warning|Write-Section|Write-Output|throw)\b",
        re.IGNORECASE,
    )
    write_cmd_re = re.compile(
        r"\b(Set-Content|Add-Content|Out-File|Clear-Content|Remove-Item|Move-Item|Rename-Item|New-Item|WriteAllText|WriteAllBytes|WriteAllLines|Delete)\b",
        re.IGNORECASE,
    )
    f_target_re = re.compile(r"(?:['\"]\s*f:\\|\$Original(?:ProjectDir|UProjectPath))", re.IGNORECASE)
    robocopy_inv_re = re.compile(r"(?:^|[;&|]\s*)(?:&\s*)?robocopy(?:\.exe)?\b", re.IGNORECASE)

    for lineno, line in enumerate(active_code.splitlines(), start=1):
        stripped_line = line.strip()
        if not stripped_line or log_only_re.match(stripped_line):
            continue

        # Never allow write/delete cmdlet on same statement targeting F:\ or $Original*
        if write_cmd_re.search(line) and f_target_re.search(line):
            violations.append(f"{rel}:{lineno}: potential write/delete command referencing F:\\ or $Original*")
        # Never allow Copy-Item -Destination targeting F:\ or $Original*
        if re.search(r"\bCopy-Item\b", line, re.IGNORECASE) and re.search(
            r"-Destination\s+(?:['\"]?f:\\|\$Original)", line, re.IGNORECASE
        ):
            violations.append(f"{rel}:{lineno}: Copy-Item destination targets F:\\ or $Original*")
        # Never allow actual robocopy invocation moving/deleting source or writing INTO F:\
        if robocopy_inv_re.search(line):
            if re.search(r"/(?:MOV|MOVE|PURGE)\b", line, re.IGNORECASE):
                violations.append(f"{rel}:{lineno}: robocopy uses destructive /MOV|/MOVE|/PURGE flag")
            if re.search(r"\brobocopy(?:\.exe)?\s+\S+\s+(?:['\"]?f:\\|\$Original)", line, re.IGNORECASE):
                violations.append(f"{rel}:{lineno}: robocopy destination targets F:\\ or $Original*")
        # Never allow output redirection `>` into F:\
        if re.search(r"(?:^|[^-])>\s*['\"]?f:\\", line, re.IGNORECASE):
            violations.append(f"{rel}:{lineno}: stream redirection targets F:\\")

    # Verify robocopy argument arrays never pass destructive flags (/MOV, /MOVE, /PURGE) with $Original*
    if re.search(r"\$roboArgs\s*=\s*@\(", active_code, re.IGNORECASE):
        m_args = re.search(r"\$roboArgs\s*=\s*@\((.*?)\)", active_code, re.IGNORECASE | re.DOTALL)
        if m_args:
            args_body = m_args.group(1)
            if re.search(r'["\']/(?:MOV|MOVE|PURGE)["\']', args_body, re.IGNORECASE):
                violations.append(f"{rel}: $roboArgs contains destructive /MOV|/MOVE|/PURGE flag")
            # Ensure $OriginalProjectDir is first (source) and NOT second (destination)
            items = [x.strip() for x in args_body.splitlines() if x.strip()]
            if len(items) >= 2 and re.search(r"(?:\$Original|f:\\)", items[1], re.IGNORECASE):
                violations.append(f"{rel}: $roboArgs destination entry targets F:\\ or $Original*")

    # Scripts that explicitly reference F:\ as a path must enforce a runtime guard
    if re.search(r'["\']f:\\', active_code, re.IGNORECASE):
        has_guard = bool(
            re.search(
                r"(SAFETY ABORT|must NEVER point inside F:\\|overlaps OriginalProjectDir|\^f:\\\\)",
                active_code,
                re.IGNORECASE,
            )
        )
        if not has_guard:
            violations.append(f"{rel}: references F:\\ path without explicit runtime safety guard")

    return violations


def check_all_scripts(repo_root: Path) -> Tuple[List[CheckResult], Dict[str, Any]]:
    results: List[CheckResult] = []
    scripts_dir = repo_root / "scripts"
    py_files = sorted(scripts_dir.rglob("*.py"))
    js_files = sorted(
        p for p in scripts_dir.rglob("*") if p.is_file() and p.suffix.lower() in (".js", ".mjs")
    )
    ps1_files = sorted(scripts_dir.rglob("*.ps1"))

    # 4A. Python scripts (py_compile to temp dir + ast.parse)
    py_failures: List[str] = []
    py_checked: List[str] = []
    with tempfile.TemporaryDirectory(prefix="farside_pyc_") as tmpdir:
        for idx, pf in enumerate(py_files):
            rel = pf.relative_to(repo_root).as_posix()
            py_checked.append(rel)
            try:
                src = pf.read_text(encoding="utf-8")
                ast.parse(src, filename=str(pf))
                cfile = Path(tmpdir) / f"mod_{idx}.pyc"
                py_compile.compile(str(pf), cfile=str(cfile), doraise=True)
            except Exception as exc:
                py_failures.append(f"{rel}: {exc}")

    results.append(
        CheckResult(
            "scripts.python_compile",
            "4_scripts_validation",
            "All Python scripts pass UTF-8 decode, `ast.parse`, and `py_compile`",
            len(py_files) > 0 and len(py_failures) == 0,
            f"Compiled {len(py_checked)} Python scripts with 0 errors: {py_checked}"
            if not py_failures
            else "; ".join(py_failures),
            metrics={"count": len(py_checked), "files": py_checked, "failures": py_failures},
        )
    )

    # 4A-bis. Self-check: verify_all_static.py uses stdlib ONLY (zero PyYAML / third-party)
    self_path = repo_root / "scripts" / "verify_all_static.py"
    stdlib_names = set(getattr(sys, "stdlib_module_names", set())) | {"__future__"}
    non_stdlib_imports: List[str] = []
    if self_path.is_file():
        tree = ast.parse(self_path.read_text(encoding="utf-8"))
        for node in ast.walk(tree):
            if isinstance(node, ast.Import):
                for alias in node.names:
                    top = alias.name.split(".")[0]
                    if top not in stdlib_names:
                        non_stdlib_imports.append(top)
            elif isinstance(node, ast.ImportFrom) and node.module:
                top = node.module.split(".")[0]
                if top not in stdlib_names:
                    non_stdlib_imports.append(top)
    results.append(
        CheckResult(
            "scripts.verify_all_static_zero_deps",
            "4_scripts_validation",
            "`scripts/verify_all_static.py` imports Python stdlib ONLY (zero PyYAML / third-party)",
            len(non_stdlib_imports) == 0,
            "Verified 100% Python stdlib imports"
            if not non_stdlib_imports
            else f"Non-stdlib imports detected: {non_stdlib_imports}",
            metrics={"non_stdlib_imports": non_stdlib_imports},
        )
    )

    # 4B. JS / MJS scripts (`node --check`)
    node_bin = shutil.which("node")
    js_failures: List[str] = []
    js_checked: List[str] = []
    node_version = ""
    if node_bin:
        _, out_nv, _ = run_cmd([node_bin, "--version"])
        node_version = out_nv.strip()
        for jf in js_files:
            rel = jf.relative_to(repo_root).as_posix()
            js_checked.append(rel)
            try:
                jf.read_text(encoding="utf-8")
            except UnicodeDecodeError as exc:
                js_failures.append(f"{rel}: UTF-8 decode error: {exc}")
                continue
            rc, _, err = run_cmd([node_bin, "--check", str(jf)], cwd=repo_root)
            if rc != 0:
                js_failures.append(f"{rel}: node --check exited {rc}: {err.strip()}")
    else:
        js_failures.append("node binary not found on PATH")

    results.append(
        CheckResult(
            "scripts.js_node_check",
            "4_scripts_validation",
            "All JS/MJS scripts pass UTF-8 decode and `node --check`",
            len(js_files) > 0 and len(js_failures) == 0,
            f"Checked {len(js_checked)} JS/MJS scripts ({node_version}) with 0 errors: {js_checked}"
            if not js_failures
            else "; ".join(js_failures),
            metrics={"node_version": node_version, "count": len(js_checked), "files": js_checked, "failures": js_failures},
        )
    )

    # 4C. PowerShell scripts (UTF-8, brace/quote balance, F:\ read-only protection)
    ps1_utf8_failures: List[str] = []
    ps1_balance_failures: List[str] = []
    ps1_fdrive_failures: List[str] = []
    ps1_checked: List[str] = []

    for psf in ps1_files:
        rel = psf.relative_to(repo_root).as_posix()
        ps1_checked.append(rel)
        try:
            raw_bytes = psf.read_bytes()
            text = raw_bytes.decode("utf-8")
        except UnicodeDecodeError as exc:
            ps1_utf8_failures.append(f"{rel}: invalid UTF-8: {exc}")
            continue

        active_code, bal_err = analyze_powershell_script(text)
        if bal_err:
            ps1_balance_failures.append(f"{rel}: {bal_err}")
        ps1_fdrive_failures.extend(check_ps1_f_drive_readonly(rel, active_code))

    results.append(
        CheckResult(
            "scripts.ps1_utf8_and_balance",
            "4_scripts_validation",
            "All PowerShell `.ps1` scripts pass UTF-8 validity and brace/paren/bracket/quote balance",
            len(ps1_files) > 0 and len(ps1_utf8_failures) == 0 and len(ps1_balance_failures) == 0,
            f"Checked {len(ps1_checked)} `.ps1` scripts; 0 UTF-8 or delimiter/quote errors"
            if not (ps1_utf8_failures or ps1_balance_failures)
            else "; ".join(ps1_utf8_failures + ps1_balance_failures),
            metrics={
                "count": len(ps1_checked),
                "files": ps1_checked,
                "utf8_failures": ps1_utf8_failures,
                "balance_failures": ps1_balance_failures,
            },
        )
    )
    results.append(
        CheckResult(
            "scripts.ps1_f_drive_readonly",
            "4_scripts_validation",
            "All PowerShell `.ps1` scripts enforce strict `F:\\` read-only protection (zero writes to `F:\\`)",
            len(ps1_files) > 0 and len(ps1_fdrive_failures) == 0,
            f"Audited {len(ps1_checked)} `.ps1` scripts; 0 destructive `F:\\` operations and runtime guards verified"
            if not ps1_fdrive_failures
            else "; ".join(ps1_fdrive_failures),
            metrics={"count": len(ps1_checked), "violations": ps1_fdrive_failures},
        )
    )

    # 4D. Standalone HTML demos (`demo/*.html`) inline <script> syntax check via `node --check`
    demo_dir = repo_root / "demo"
    html_files = sorted(demo_dir.glob("*.html")) if demo_dir.is_dir() else []
    html_js_failures: List[str] = []
    html_scripts_checked = 0
    if html_files and node_bin:
        with tempfile.TemporaryDirectory(prefix="farside_html_js_") as tmpdir:
            for hf in html_files:
                rel = hf.relative_to(repo_root).as_posix()
                try:
                    htxt = hf.read_text(encoding="utf-8")
                except UnicodeDecodeError as exc:
                    html_js_failures.append(f"{rel}: UTF-8 decode error: {exc}")
                    continue
                for s_idx, m_sc in enumerate(
                    re.finditer(r"<script([^>]*)>(.*?)</script>", htxt, re.DOTALL | re.IGNORECASE),
                    start=1,
                ):
                    attrs = m_sc.group(1)
                    if re.search(r"\bsrc\s*=", attrs, re.IGNORECASE):
                        continue
                    code = m_sc.group(2)
                    html_scripts_checked += 1
                    is_mod = bool(re.search(r'\btype\s*=\s*["\']module["\']', attrs, re.IGNORECASE))
                    tmp_js = Path(tmpdir) / f"{hf.stem}_{s_idx}{'.mjs' if is_mod else '.js'}"
                    tmp_js.write_text(code, encoding="utf-8")
                    rc, _, err = run_cmd([node_bin, "--check", str(tmp_js)], cwd=repo_root)
                    if rc != 0:
                        html_js_failures.append(f"{rel} <script #{s_idx}>: node --check exited {rc}: {err.strip()}")
    if html_files:
        results.append(
            CheckResult(
                "scripts.demo_html_inline_js",
                "4_scripts_validation",
                "All `demo/*.html` inline `<script>` blocks pass `node --check`",
                bool(node_bin) and html_scripts_checked > 0 and len(html_js_failures) == 0,
                f"Checked {html_scripts_checked} inline <script> blocks across {len(html_files)} HTML demos ({node_version}); 0 JS syntax errors"
                if not html_js_failures
                else "; ".join(html_js_failures),
                metrics={
                    "html_files": [p.relative_to(repo_root).as_posix() for p in html_files],
                    "inline_scripts_checked": html_scripts_checked,
                    "failures": html_js_failures,
                },
            )
        )

    return results, {
        "python_scripts": py_checked,
        "js_scripts": js_checked,
        "powershell_scripts": ps1_checked,
        "node_version": node_version,
    }


# ==============================================================================
# 5. .gitignore Enforcement Validation
# ==============================================================================


def check_gitignore_enforcement(repo_root: Path) -> Tuple[List[CheckResult], Dict[str, Any]]:
    results: List[CheckResult] = []
    git_bin = shutil.which("git")
    if not git_bin:
        results.append(
            CheckResult(
                "gitignore.git_available",
                "5_gitignore_enforcement",
                "`git` binary available for `.gitignore` enforcement probes",
                False,
                "git binary not found on PATH",
            )
        )
        return results, {}

    rc_ls, out_ls, err_ls = run_cmd([git_bin, "ls-files"], cwd=repo_root)
    if rc_ls != 0:
        results.append(
            CheckResult(
                "gitignore.git_ls_files",
                "5_gitignore_enforcement",
                "Enumerate tracked Git index files",
                False,
                f"git ls-files failed (rc={rc_ls}): {err_ls.strip()}",
            )
        )
        return results, {}

    tracked_set = set(out_ls.splitlines())

    # 5A. Must be tracked and NOT ignored
    must_track = [
        "vibelab.yaml",
        "scripts/windows/00_inspect_rig_env.ps1",
        "scripts/windows/01_sync_and_configure_project.ps1",
        "scripts/windows/02_editor_setup_farside_level.py",
        "scripts/windows/03_build_win64_and_pico_apk.ps1",
        "scripts/windows/04_run_30min_soak_test.ps1",
        "scripts/windows/05_capture_live_ue_and_terminal.ps1",
        "scripts/windows/RUN_ALL_ON_WINDOWS.ps1",
        "ue_upgrade/Source/FarsideDriftCore/FarsideDriftCore.Build.cs",
    ]
    track_failures: List[str] = []
    for rel in must_track:
        if rel not in tracked_set:
            track_failures.append(f"{rel}: not tracked in git index")
        rc_ign, out_ign, _ = run_cmd([git_bin, "check-ignore", "--no-index", "-v", rel], cwd=repo_root)
        if rc_ign == 0:
            track_failures.append(f"{rel}: matched by ignore rule ({out_ign.strip()})")

    results.append(
        CheckResult(
            "gitignore.must_track",
            "5_gitignore_enforcement",
            "Critical release/build files (`vibelab.yaml`, `scripts/windows/*`, `FarsideDriftCore`) tracked & unignored",
            len(track_failures) == 0,
            f"Verified {len(must_track)} critical tracked paths (0 ignored)"
            if not track_failures
            else "; ".join(track_failures),
            metrics={"checked_paths": must_track, "failures": track_failures},
        )
    )

    # 5B. Must be ignored by .gitignore
    must_ignore_probes = [
        ".vibelab/",
        ".vibelab/state.json",
        "assets/",
        "assets/icon_1024x1024.jpg",
        ".env",
        ".env.local",
        "vibelab/vibelab.local.yaml",
        "vibelab/secrets/token.txt",
        "release.keystore",
        "signing.jks",
        "private.pem",
        "api_secret.json",
        "Binaries/Win64/FarsideDrift.dll",
        "Intermediate/Build/test.obj",
        "Saved/Logs/SpaceVR.log",
        "FarsideDrift-arm64.apk",
        "SpaceVR.exe",
        "libUnreal.so",
        "FarsideDrift.pak",
    ]
    ignore_failures: List[str] = []
    ignore_rules_matched: Dict[str, str] = {}
    for probe in must_ignore_probes:
        rc_ign, out_ign, _ = run_cmd([git_bin, "check-ignore", "--no-index", "-v", probe], cwd=repo_root)
        if rc_ign != 0:
            ignore_failures.append(f"{probe}: NOT ignored by .gitignore")
        else:
            ignore_rules_matched[probe] = out_ign.strip().split("\t")[0]

    results.append(
        CheckResult(
            "gitignore.must_ignore",
            "5_gitignore_enforcement",
            "`.vibelab/`, `/assets/`, secrets, keystores, UE build dirs, and binaries are ignored",
            len(ignore_failures) == 0,
            f"All {len(must_ignore_probes)} sensitive/binary probes matched `.gitignore` rules"
            if not ignore_failures
            else "; ".join(ignore_failures),
            metrics={"probes_tested": len(must_ignore_probes), "matched_rules": ignore_rules_matched, "failures": ignore_failures},
        )
    )

    # 5C. Verify zero forbidden paths are currently tracked in git index
    forbidden_tracked = [
        f
        for f in sorted(tracked_set)
        if f.startswith("assets/")
        or f.startswith(".vibelab/")
        or f.startswith(".pico/")
        or f.endswith((".apk", ".exe", ".dll", ".so", ".dylib", ".pak", ".keystore", ".jks", ".pem", ".key"))
        or f in (".env", "vibelab/vibelab.local.yaml")
    ]
    results.append(
        CheckResult(
            "gitignore.clean_git_index",
            "5_gitignore_enforcement",
            "Zero forbidden files (`assets/*`, `.vibelab/*`, secrets, binaries) exist in Git index",
            len(forbidden_tracked) == 0,
            f"Inspected {len(tracked_set)} tracked Git files; 0 forbidden index entries"
            if not forbidden_tracked
            else f"Forbidden tracked files: {forbidden_tracked}",
            metrics={"tracked_file_count": len(tracked_set), "forbidden_tracked": forbidden_tracked},
        )
    )

    return results, {
        "tracked_file_count": len(tracked_set),
        "must_track_count": len(must_track),
        "must_ignore_probes_count": len(must_ignore_probes),
    }


# ==============================================================================
# 6. Secret & PII Leak Scan Across All Tracked Git Files
# ==============================================================================

# Construct sensitive-header regex via concatenation so this verifier script
# never contains a literal private-key header string itself.
_PEM_BEGIN = "-----BEGIN "
_PEM_END = "PRIVATE KEY-----"

SECRET_PATTERNS: List[Tuple[str, re.Pattern[str]]] = [
    ("openai_or_anthropic_key", re.compile(r"\bsk-(?:ant-|proj-)?[A-Za-z0-9_-]{20,}\b")),
    ("tripo_api_key", re.compile(r"\btsk_[A-Za-z0-9_-]{16,}\b")),
    ("github_pat", re.compile(r"\b(?:ghp|gho|ghu|ghs|ghr)_[A-Za-z0-9]{20,}\b")),
    ("github_fine_grained_pat", re.compile(r"\bgithub_pat_[A-Za-z0-9_]{20,}\b")),
    ("aws_access_key_id", re.compile(r"\bAKIA[0-9A-Z]{16}\b")),
    ("google_api_key", re.compile(r"\bAIza[0-9A-Za-z_-]{35}\b")),
    ("figma_pat", re.compile(r"\bfigd_[A-Za-z0-9_-]{20,}\b")),
    ("slack_token", re.compile(r"\bxox[baprs]-[0-9A-Za-z-]{16,}\b")),
    ("stripe_live_key", re.compile(r"\b(?:sk|rk)_live_[0-9A-Za-z]{16,}\b")),
    ("private_key_pem", re.compile(_PEM_BEGIN + r"(?:RSA |EC |OPENSSH |DSA |ENCRYPTED )?" + _PEM_END)),
    ("jwt_token", re.compile(r"\beyJ[A-Za-z0-9_-]{12,}\.[A-Za-z0-9_-]{12,}\.[A-Za-z0-9_-]{12,}\b")),
    ("cn_mobile_phone", re.compile(r"(?<!\d)(?:\+?86[\s-]?)?1[3-9]\d{9}(?!\d)")),
    (
        "hardcoded_secret_assignment",
        re.compile(
            r"""\b(?:TRIPO_API_KEY|FIGMA_TOKEN|OPENAI_API_KEY|GITHUB_TOKEN|PICO_SECRET|API_SECRET)\s*[:=]\s*['"](?!<)(?!\$\{?)(?!REPLACE)[A-Za-z0-9_\-./+=]{16,}['"]"""
        ),
    ),
]


def check_secret_and_pii_scan(repo_root: Path) -> Tuple[List[CheckResult], Dict[str, Any]]:
    results: List[CheckResult] = []
    git_bin = shutil.which("git")
    tracked: List[str] = []
    untracked_deliverables: List[str] = []
    if git_bin:
        rc, out, _ = run_cmd([git_bin, "ls-files"], cwd=repo_root)
        if rc == 0:
            tracked = [ln for ln in out.splitlines() if ln.strip()]
        rc_u, out_u, _ = run_cmd(
            [git_bin, "ls-files", "--others", "--exclude-standard"], cwd=repo_root
        )
        if rc_u == 0:
            # Scan all untracked non-ignored repo deliverables, skipping local CLI tool state (.tripo/)
            untracked_deliverables = [
                ln
                for ln in out_u.splitlines()
                if ln.strip() and not ln.startswith(".tripo/") and ln != "audit_static_results.json"
            ]

    scan_paths = sorted(set(tracked) | set(untracked_deliverables))

    findings: List[Dict[str, Any]] = []
    scanned_text_files = 0
    skipped_binary_files = 0

    for rel in scan_paths:
        fpath = repo_root / rel
        if not fpath.is_file():
            continue
        raw = fpath.read_bytes()
        if b"\x00" in raw[:8192]:
            skipped_binary_files += 1
            continue
        try:
            text = raw.decode("utf-8")
        except UnicodeDecodeError:
            skipped_binary_files += 1
            continue
        scanned_text_files += 1
        for rule_name, pattern in SECRET_PATTERNS:
            for match in pattern.finditer(text):
                lineno = text.count("\n", 0, match.start()) + 1
                # NEVER echo matched secret/PII value! Record metadata only.
                findings.append(
                    {
                        "file": rel,
                        "line": lineno,
                        "rule": rule_name,
                        "matched_length": len(match.group(0)),
                    }
                )

    results.append(
        CheckResult(
            "security.secret_and_pii_scan",
            "6_secret_and_pii_scan",
            "Zero API keys, tokens, private keys, or personal phone numbers across all tracked & deliverable files",
            len(findings) == 0 and scanned_text_files > 0,
            f"Scanned {scanned_text_files} text files ({len(tracked)} tracked Git files + local deliverables, "
            f"{skipped_binary_files} binary skipped) across {len(SECRET_PATTERNS)} rules; 0 leaks detected"
            if not findings
            else f"DETECTED {len(findings)} potential secret/PII findings: "
            + ", ".join(f"{f['file']}:{f['line']}[{f['rule']}]" for f in findings),
            metrics={
                "tracked_git_files": len(tracked),
                "total_scanned_text_files": scanned_text_files,
                "skipped_binary_files": skipped_binary_files,
                "rules_count": len(SECRET_PATTERNS),
                "findings_count": len(findings),
                "findings": findings,
            },
        )
    )
    return results, {
        "tracked_git_files": len(tracked),
        "scanned_text_files": scanned_text_files,
        "rules_count": len(SECRET_PATTERNS),
        "findings_count": len(findings),
    }


# ==============================================================================
# Main Runner & JSON Report Generation
# ==============================================================================


def collect_environment_info(repo_root: Path) -> Dict[str, Any]:
    git_bin = shutil.which("git")
    head_sha = None
    branch = None
    if git_bin:
        rc, out, _ = run_cmd([git_bin, "rev-parse", "HEAD"], cwd=repo_root)
        if rc == 0:
            head_sha = out.strip()
        rc_b, out_b, _ = run_cmd([git_bin, "rev-parse", "--abbrev-ref", "HEAD"], cwd=repo_root)
        if rc_b == 0:
            branch = out_b.strip()

    tripo_bin = shutil.which("tripo")
    tripo_ver = None
    if tripo_bin:
        rc_t, out_t, _ = run_cmd([tripo_bin, "--version"])
        if rc_t == 0:
            tripo_ver = out_t.strip()

    return {
        "os": platform.platform(),
        "machine": platform.machine(),
        "python_version": platform.python_version(),
        "git_branch": branch,
        "git_head_sha": head_sha,
        "tripo_cli_version": tripo_ver,
    }


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="FARSIDE DRIFT — Zero-dependency static verification suite (PICO Space Program 2026)"
    )
    parser.add_argument(
        "--repo-root",
        type=Path,
        default=Path(__file__).resolve().parent.parent,
        help="Repository root directory (defaults to parent of scripts/)",
    )
    parser.add_argument(
        "--json-out",
        type=Path,
        default=None,
        help="Path for machine-readable JSON output (default: <repo-root>/audit_static_results.json)",
    )
    args = parser.parse_args(argv)

    repo_root = args.repo_root.resolve()
    json_out = (args.json_out or (repo_root / "audit_static_results.json")).resolve()

    env_info = collect_environment_info(repo_root)

    s1_res, s1_meta = check_vibelab_yaml(repo_root)
    s2_res, s2_meta = check_vibelab_assets(repo_root)
    s3_res, s3_meta = check_cpp_module(repo_root)
    s4_res, s4_meta = check_all_scripts(repo_root)
    s5_res, s5_meta = check_gitignore_enforcement(repo_root)
    s6_res, s6_meta = check_secret_and_pii_scan(repo_root)

    all_results: List[CheckResult] = s1_res + s2_res + s3_res + s4_res + s5_res + s6_res
    passed_count = sum(1 for r in all_results if r.passed)
    failed_count = sum(1 for r in all_results if not r.passed)
    warnings_count = sum(len(r.warnings) for r in all_results)
    overall_pass = failed_count == 0

    report: Dict[str, Any] = {
        "schema_version": "1.0.0",
        "project": "FARSIDE DRIFT (PICO Space Program 2026 China Region)",
        "generated_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "repo_root": str(repo_root),
        "environment": env_info,
        "overall_status": "PASS" if overall_pass else "FAIL",
        "exit_code": 0 if overall_pass else 1,
        "summary": {
            "total_checks": len(all_results),
            "passed_checks": passed_count,
            "failed_checks": failed_count,
            "warnings_count": warnings_count,
        },
        "sections": {
            "1_vibelab_yaml": {"meta": s1_meta, "checks": [r.to_dict() for r in s1_res]},
            "2_vibelab_assets": {"meta": s2_meta, "checks": [r.to_dict() for r in s2_res]},
            "3_cpp_core_module": {"meta": s3_meta, "checks": [r.to_dict() for r in s3_res]},
            "4_scripts_validation": {"meta": s4_meta, "checks": [r.to_dict() for r in s4_res]},
            "5_gitignore_enforcement": {"meta": s5_meta, "checks": [r.to_dict() for r in s5_res]},
            "6_secret_and_pii_scan": {"meta": s6_meta, "checks": [r.to_dict() for r in s6_res]},
        },
        "pending_non_static_gates": {
            "win64_ue55_compile_and_package": "[PENDING WINDOWS EXECUTION]",
            "android_arm64_vulkan_apk_build": "[PENDING WINDOWS EXECUTION]",
            "desktop_nohmd_7act_playthrough_and_30min_soak": "[PENDING WINDOWS EXECUTION]",
            "pico_4_ultra_install_launch_resume_exit_and_30min_soak": "[PENDING HEADSET TEST]",
            "vibelab_real_screenshot_replacement_and_publish": "[PENDING WINDOWS EXECUTION / HEADSET CAPTURE]",
        },
    }

    json_out.parent.mkdir(parents=True, exist_ok=True)
    json_out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    # Emit crisp human-readable terminal audit report
    sep = "=" * 78
    print(sep)
    print("FARSIDE DRIFT — STATIC VERIFICATION SUITE (ZERO EXTERNAL PYTHON DEPENDENCIES)")
    print(sep)
    print(f"Timestamp (UTC) : {report['generated_utc']}")
    print(f"Repo Root       : {repo_root}")
    print(f"Git Branch/HEAD : {env_info.get('git_branch')} @ {env_info.get('git_head_sha')}")
    print(f"Host / Python   : {env_info.get('os')} | Python {env_info.get('python_version')}")
    print(f"JSON Artifact   : {json_out}")
    print(sep)

    section_titles = {
        "1_vibelab_yaml": "[1/6] vibelab.yaml Schema & PICO CLI Readiness",
        "2_vibelab_assets": "[2/6] Vibe Lab Visual Assets (assets/ & vibelab/assets/)",
        "3_cpp_core_module": "[3/6] UE 5.5 C++/C# Core Module (FarsideDriftCore)",
        "4_scripts_validation": "[4/6] Scripts Validation (Python / JS / PowerShell)",
        "5_gitignore_enforcement": "[5/6] .gitignore Enforcement & Clean Git Index",
        "6_secret_and_pii_scan": "[6/6] Secret & PII Leak Scan",
    }

    for sec_key, sec_title in section_titles.items():
        sec_checks = [r for r in all_results if r.section == sec_key]
        sec_pass = sum(1 for r in sec_checks if r.passed)
        print(f"\n{sec_title} ({sec_pass}/{len(sec_checks)} PASS)")
        print("-" * 78)
        for r in sec_checks:
            badge = "PASS" if r.passed else "FAIL"
            print(f"  [{badge}] {r.check_id}: {r.detail}")
            for w in r.warnings:
                print(f"         WARN: {w}")

    print("\n" + sep)
    print(
        f"OVERALL STATIC VERDICT: {report['overall_status']} "
        f"({passed_count}/{len(all_results)} PASS, {failed_count} FAIL, {warnings_count} WARN)"
    )
    print("NOTE: Windows UE 5.5 compile/APK/soak = [PENDING WINDOWS EXECUTION];")
    print("      PICO 4 Ultra runtime/30m soak   = [PENDING HEADSET TEST].")
    print(sep)
    return 0 if overall_pass else 1


if __name__ == "__main__":
    sys.exit(main())
