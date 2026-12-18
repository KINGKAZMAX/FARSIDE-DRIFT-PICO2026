#!/usr/bin/env python3
"""
FARSIDE DRIFT — Tripo H3.5 Hero Props Automation Wrapper (`tripo-cli` / v3.5-20261108)
PICO Space Program 2026 (China Region)

Generates 3 decimated, low-poly, baked-PBR `.glb` hero props for Unreal Engine 5.5
& PICO 4 Ultra (Android ARM64 Vulkan):
  1. space_mailbox_terminal  (Act 5-6 Space Mailbox interactive terminal -> AFarsideSpaceMailbox)
  2. lunar_relay_core        (Act 4-5 Farside Orbital Relay repair unit -> AFarsideRelayBeacon)
  3. damaged_gyro_thruster   (Act 1-4 Damaged RCS gyro thruster debris evidence prop)

SAFETY & CREDIT PROTECTION:
  - `--dry-run` is ENABLED BY DEFAULT. Running without flags spends ZERO credits
    and makes ZERO network calls (uses `tripo make --dry-run --json` local planner).
  - Spending credits requires passing `--execute-paid-generation` explicitly.
  - ZERO credential printing: NEVER reads, logs, or echoes `TRIPO_API_KEY`,
    `~/.tripo` contents, or any secret token; sanitizes subprocess stderr/stdout
    against token patterns before displaying or writing manifests.
  - NEVER touches `F:\\` original graduation project paths; refuses any output
    path targeting `F:\\` or `SpaceVR_ShouBing`.
"""

from __future__ import annotations

import argparse
import dataclasses
import datetime as dt
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional, Sequence, Tuple


DEFAULT_TRIPO_MODEL = "v3.5-20261108"  # Tripo H3.5 wire model version
DEFAULT_DECIMATE_MODEL = "v3.0"  # Required for smart_uv=true + baked PBR textures
DEFAULT_TIMEOUT_SECONDS = 1800  # Per tripo-cli guidance: never use <15 min timeout

# Secret redaction guard (ensures zero credential leakage even if a subprocess echoes something)
_REDACT_PATTERNS = [
    re.compile(r"\btsk_[A-Za-z0-9_-]{8,}\b"),
    re.compile(r"\bBearer\s+[A-Za-z0-9._-]{12,}\b", re.IGNORECASE),
    re.compile(r"(TRIPO_API_KEY\s*=\s*)\S+", re.IGNORECASE),
]


def redact_secrets(text: str) -> str:
    sanitized = text
    for pat in _REDACT_PATTERNS:
        sanitized = pat.sub("[REDACTED]", sanitized)
    return sanitized


@dataclasses.dataclass(frozen=True)
class HeroPropSpec:
    prop_id: str
    display_name: str
    ue_actor_binding: str
    target_ue_content_path: str
    target_height_cm: float
    face_limit_tris: int
    texture_size_px: int
    seed: int
    prompt: str
    negative_prompt: str


HERO_PROPS: Dict[str, HeroPropSpec] = {
    "space_mailbox_terminal": HeroPropSpec(
        prop_id="space_mailbox_terminal",
        display_name="Space Mailbox Outpost Terminal (太空邮箱终端)",
        ue_actor_binding="AFarsideSpaceMailbox (Act 5-6 Interactive Terminal)",
        target_ue_content_path="/Game/FarsideDrift/Props/TripoH35/SM_SpaceMailboxTerminal",
        target_height_cm=165.0,
        face_limit_tris=8000,
        texture_size_px=2048,
        seed=20260501,
        prompt=(
            "Hard-surface sci-fi lunar outpost space mailbox communication terminal, "
            "upright ruggedized aerospace white ceramic and matte titanium pedestal, "
            "recessed amber-lit letter dispatch slot with sealed mechanical latch, "
            "compact parabolic Earth-link micro-dish mounted on top, weathered lunar "
            "regolith dust along the base bolts, realistic NASA Artemis industrial design, "
            "clean watertight silhouette, game-ready hero prop, neutral studio lighting"
        ),
        negative_prompt="blurry, organic, cartoon, floating detached parts, text watermark, low quality",
    ),
    "lunar_relay_core": HeroPropSpec(
        prop_id="lunar_relay_core",
        display_name="Lunar Farside Relay Core Module (月背中继信标核心)",
        ue_actor_binding="AFarsideRelayBeacon (Act 4-5 Three-Node Repair Sequence)",
        target_ue_content_path="/Game/FarsideDrift/Props/TripoH35/SM_LunarRelayCore",
        target_height_cm=190.0,
        face_limit_tris=6500,
        texture_size_px=2048,
        seed=20260502,
        prompt=(
            "Hard-surface aerospace lunar surface orbital relay beacon core, "
            "hexagonal gold MLI thermal foil core chassis mounted on three heavy landing struts, "
            "exposed modular fiber-optic capacitor bay with copper heat pipes and status beacon ring, "
            "folded twin directional S-band transceiver dishes on top mast, dusted with fine gray lunar regolith, "
            "realistic hard-sci-fi spacecraft hardware, clean manifold geometry, game-ready hero prop"
        ),
        negative_prompt="blurry, organic, medieval, fantasy, thin paper-like planes, floating debris",
    ),
    "damaged_gyro_thruster": HeroPropSpec(
        prop_id="damaged_gyro_thruster",
        display_name="Damaged RCS Gyro Thruster Assembly (受损陀螺仪姿控反推引擎)",
        ue_actor_binding="Act 1-4 Lunar Crash Debris & EVA Evidence Prop",
        target_ue_content_path="/Game/FarsideDrift/Props/TripoH35/SM_DamagedGyroThruster",
        target_height_cm=95.0,
        face_limit_tris=5500,
        texture_size_px=2048,
        seed=20260503,
        prompt=(
            "Hard-surface damaged spacecraft attitude control gyro and thruster assembly, "
            "heat-scorched titanium bell nozzle with carbon soot, cracked 3-axis reaction wheel gyroscope housing, "
            "bent stainless propellant manifold tubes, torn gold Kapton insulation foil, "
            "realistic Apollo and Artemis aerospace engineering prop, compact solid silhouette for VR inspection"
        ),
        negative_prompt="blurry, cartoon, intact shiny toy, floating disconnected shards, low detail",
    ),
}


UE55_IMPORT_CHECKLIST = """
==============================================================================
UE 5.5 + PICO 4 Ultra (Android ARM64 Vulkan) GLB / FBX Hero Prop Import Checklist
==============================================================================
[SAFETY RULE]
  * Import ONLY into the competition working copy:
      G:\\PICO_Moon_2026\\FarsideDrift\\Content\\FarsideDrift\\Props\\TripoH35\\
  * NEVER import, copy, or modify anything under F:\\ original graduation project!

[1. Geometry & Scale (UE 5.5 Interchange GLB / FBX Importer)]
  [ ] Confirm file format: `.glb` (default baked PBR output from Tripo decimate v3.0)
      or optional `.fbx` (`--export-fbx`, `+X` forward, bottom-center pivot).
  [ ] Scale calibration (UE 1 unit = 1 cm):
        - SM_SpaceMailboxTerminal : Target height ~165 cm (eye-level EVA interaction)
        - SM_LunarRelayCore       : Target height ~190 cm (readable beacon mast silhouette)
        - SM_DamagedGyroThruster  : Target height  ~95 cm (waist-high lunar debris prop)
  [ ] Enable `Combine Meshes = True` and `Bake Pivot in Vertex` / verify bottom-center pivot.
  [ ] Disable `Build Nanite` on Android Vulkan static meshes (mobile Vulkan path uses
      standard StaticMesh LODs, NOT Nanite!).
  [ ] Collision: Set `Collision Complexity = Use Simple Collision As Complex` or generate
      8-DOP / 10-DOP Convex Hull (`UCX_<MeshName>`) so EVA raycast & movement stay crisp.

[2. Triangle Budget & LOD Chain (PICO 4 Ultra 72/90 Hz Mobile Vulkan Target)]
  [ ] Verify Tripo decimated LOD0 triangle budgets:
        - space_mailbox_terminal <= 8,000 tris  (LOD1 50% @ ScreenSize 0.25, LOD2 25% @ 0.10)
        - lunar_relay_core       <= 6,500 tris  (LOD1 50% @ ScreenSize 0.25, LOD2 25% @ 0.10)
        - damaged_gyro_thruster  <= 5,500 tris  (LOD1 50% @ ScreenSize 0.25, LOD2 25% @ 0.10)
        - Combined hero prop triangle budget <= 20,000 tris total.
  [ ] Generate Lightmap UV Channel 1 (`Generate Lightmap UVs = True`, min res 64-128)
      while preserving Tripo smart-UV baked PBR layout on Channel 0.

[3. Baked PBR Material & ASTC Texture Compression]
  [ ] BaseColor (`T_*_BC`)  : Compression = Default (DXT1/BC7 Win64, ASTC 6x6 Android), sRGB = True.
  [ ] Normal (`T_*_N`)      : Compression = Normalmap (BC5 / ASTC), sRGB = False.
                              Verify `Flip Green Channel` (glTF uses OpenGL +Y; UE uses DirectX -Y;
                              UE 5.5 glTF Interchange flips automatically — double-check specular seam!).
  [ ] ORM / MRA (`T_*_ORM`) : Compression = Masks (no sRGB), sRGB = False.
                              Verify channel mapping (`R=AO, G=Roughness, B=Metallic`).
  [ ] Per-platform Max Texture Size:
        - Win64   : 2048 px
        - Android : 1024 px override in Texture Group / Device Profile (keeps VRAM & ASTC cook lean).
  [ ] Assign a lightweight Material Instance (`MI_FarsideHeroProp_Mobile`) with zero
      complex subsurface/raytracing nodes; optionally add an Emissive Mask scalar parameter
      driven by `AFarsideRelayBeacon` / `AFarsideSpaceMailbox` C++ state changes.

[4. C++ Actor Binding & Verification Gate]
  [ ] Assign `SM_SpaceMailboxTerminal` to `AFarsideSpaceMailbox` mesh slot in `FarsideDrift_Main`.
  [ ] Assign `SM_LunarRelayCore` to the 3 `AFarsideRelayBeacon` nodes in `FarsideDrift_Main`.
  [ ] Place `SM_DamagedGyroThruster` near the Act 3-4 landing/debris zone as scannable evidence.
  [ ] Run `03_build_win64_and_pico_apk.ps1` + `04_run_30min_soak_test.ps1` [PENDING WINDOWS EXECUTION]
      and verify frame pacing on PICO 4 Ultra [PENDING HEADSET TEST].
==============================================================================
""".strip("\n")


def resolve_tripo_cli() -> Tuple[Optional[List[str]], Optional[str]]:
    """
    Locate installed `tripo` CLI binary (from `tripo-cli` npm package).
    Returns (cmd_prefix, version_string).
    """
    tripo_bin = shutil.which("tripo")
    if not tripo_bin:
        return None, None
    try:
        proc = subprocess.run(
            [tripo_bin, "--version"],
            capture_output=True,
            text=True,
            timeout=15,
            check=False,
        )
        ver = proc.stdout.strip() if proc.returncode == 0 else None
        return [tripo_bin], ver
    except Exception:
        return [tripo_bin], None


def detect_auth_presence_redacted() -> Dict[str, Any]:
    """
    Check whether Tripo credentials exist WITHOUT EVER reading or printing key values.
    """
    env_present = bool(os.environ.get("TRIPO_API_KEY", "").strip())
    tripo_config_dir = Path.home() / ".tripo"
    local_profile_present = tripo_config_dir.exists()
    return {
        "env_TRIPO_API_KEY_set": env_present,
        "local_tripo_dir_present": local_profile_present,
        "note": "Credential values are never read or printed by this script.",
    }


def validate_output_dir_safety(out_dir: Path) -> None:
    norm = str(out_dir.resolve()).replace("/", "\\").lower()
    if norm.startswith("f:\\") or "spacevr_shoubing" in norm:
        raise ValueError(
            f"SAFETY ABORT: Refusing output directory targeting protected original project path: {out_dir}"
        )


def build_tripo_make_command(
    cli_prefix: List[str],
    spec: HeroPropSpec,
    out_dir: Path,
    model_version: str,
    decimate_model: str,
    texture_quality: str,
    export_fbx: bool,
    dry_run: bool,
    timeout_seconds: int,
) -> List[str]:
    """
    Build deterministic `tripo make` command for Tripo H3.5 + decimate baked PBR `.glb`.
    """
    chain_steps = [
        f"decimate:model={decimate_model},face_limit={spec.face_limit_tris},smart_uv=true,bake=true"
    ]
    if export_fbx:
        chain_steps.append(
            f"convert:format=FBX,texture_size={spec.texture_size_px},pivot_to_center_bottom=true,export_orientation=+x"
        )
    chain_str = ",".join(chain_steps)

    cmd = list(cli_prefix) + [
        "make",
        spec.prompt,
        "--model",
        model_version,
        "--seed",
        str(spec.seed),
        "-p",
        "texture=true",
        "-p",
        "pbr=true",
        "-p",
        f"texture_quality={texture_quality}",
        "-p",
        "auto_size=true",
        "-p",
        f"negative_prompt={spec.negative_prompt}",
        "--then",
        chain_str,
        "--name",
        f"farside_{spec.prop_id}",
        "-o",
        str(out_dir / spec.prop_id),
        "--timeout",
        str(timeout_seconds),
        "--json",
        "--yes",
        "--no-open",
    ]
    if dry_run:
        cmd.append("--dry-run")
    return cmd


def run_cli_command(cmd: Sequence[str], timeout: int) -> Tuple[int, str, str]:
    proc = subprocess.run(
        list(cmd),
        capture_output=True,
        text=True,
        timeout=timeout,
        check=False,
    )
    return proc.returncode, redact_secrets(proc.stdout), redact_secrets(proc.stderr)


def parse_args(argv: Optional[Sequence[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "FARSIDE DRIFT Tripo H3.5 hero prop generator wrapper. "
            "Safe --dry-run is ON by default; pass --execute-paid-generation to spend credits."
        )
    )
    parser.add_argument(
        "--props",
        default=",".join(HERO_PROPS.keys()),
        help=(
            "Comma-separated prop IDs to plan/generate "
            f"(default: {','.join(HERO_PROPS.keys())})"
        ),
    )
    parser.add_argument(
        "--model",
        default=DEFAULT_TRIPO_MODEL,
        help=f"Tripo wire model version (default: {DEFAULT_TRIPO_MODEL} = Tripo H3.5)",
    )
    parser.add_argument(
        "--decimate-model",
        default=DEFAULT_DECIMATE_MODEL,
        choices=["v3.0", "v2.0"],
        help=f"Tripo mesh decimate model (default: {DEFAULT_DECIMATE_MODEL}, required for smart_uv)",
    )
    parser.add_argument(
        "--texture-quality",
        default="standard",
        choices=["standard", "detailed"],
        help="Baked PBR texture quality tier (default: standard)",
    )
    parser.add_argument(
        "--export-fbx",
        action="store_true",
        help="Also chain `convert:format=FBX` after decimated baked PBR `.glb`",
    )
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=Path(__file__).resolve().parent.parent / "tripo_generated_props",
        help="Local output directory for generated props (default: <repo>/tripo_generated_props)",
    )
    parser.add_argument(
        "--timeout",
        type=int,
        default=DEFAULT_TIMEOUT_SECONDS,
        help=f"Per-prop task watch timeout in seconds (minimum 900, default: {DEFAULT_TIMEOUT_SECONDS})",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        default=True,
        help="Plan & locally validate via `tripo make --dry-run --json` with ZERO credits spent (DEFAULT ON)",
    )
    parser.add_argument(
        "--execute-paid-generation",
        action="store_true",
        default=False,
        help="REQUIRED explicit opt-in flag to disable --dry-run and spend real Tripo credits",
    )
    parser.add_argument(
        "--no-cli-validate",
        action="store_true",
        default=False,
        help="In dry-run mode, skip calling local `tripo make --dry-run --json` validator",
    )
    parser.add_argument(
        "--print-ue-checklist",
        action="store_true",
        default=False,
        help="Print only the UE 5.5 FBX/GLB import & PICO 4 Ultra optimization checklist and exit",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        default=False,
        help="Emit machine-readable JSON summary to stdout",
    )
    return parser.parse_args(argv)


def main(argv: Optional[Sequence[str]] = None) -> int:
    args = parse_args(argv)

    if args.print_ue_checklist:
        print(UE55_IMPORT_CHECKLIST)
        return 0

    if args.timeout < 900:
        print("ERROR: --timeout must be >= 900 seconds per tripo-cli long-running task guidance.", file=sys.stderr)
        return 2

    selected_ids = [p.strip() for p in args.props.split(",") if p.strip()]
    unknown = [p for p in selected_ids if p not in HERO_PROPS]
    if not selected_ids or unknown:
        print(
            f"ERROR: Invalid --props selection: {unknown}. Allowed: {list(HERO_PROPS.keys())}",
            file=sys.stderr,
        )
        return 2

    validate_output_dir_safety(args.out_dir)

    # Dry-run stays ON unless explicit `--execute-paid-generation` is passed!
    effective_dry_run = not args.execute_paid_generation

    cli_prefix, cli_version = resolve_tripo_cli()
    auth_status = detect_auth_presence_redacted()

    if not effective_dry_run:
        if not cli_prefix:
            print(
                "ERROR: `--execute-paid-generation` requires installed `tripo` CLI (`npm install -g tripo-cli`).",
                file=sys.stderr,
            )
            return 3
        if not (auth_status["env_TRIPO_API_KEY_set"] or auth_status["local_tripo_dir_present"]):
            print(
                "ERROR: No Tripo authentication detected (neither TRIPO_API_KEY env var nor ~/.tripo profile). "
                "Run `tripo login --region cn` (or `--region ov`) first.",
                file=sys.stderr,
            )
            return 3
        args.out_dir.mkdir(parents=True, exist_ok=True)

    effective_cli_prefix = cli_prefix or ["tripo"]
    prop_results: List[Dict[str, Any]] = []
    any_error = False

    for prop_id in selected_ids:
        spec = HERO_PROPS[prop_id]
        cmd = build_tripo_make_command(
            cli_prefix=effective_cli_prefix,
            spec=spec,
            out_dir=args.out_dir,
            model_version=args.model,
            decimate_model=args.decimate_model,
            texture_quality=args.texture_quality,
            export_fbx=args.export_fbx,
            dry_run=effective_dry_run,
            timeout_seconds=args.timeout,
        )

        entry: Dict[str, Any] = {
            "prop_id": spec.prop_id,
            "display_name": spec.display_name,
            "ue_actor_binding": spec.ue_actor_binding,
            "target_ue_content_path": spec.target_ue_content_path,
            "target_height_cm": spec.target_height_cm,
            "face_limit_tris": spec.face_limit_tris,
            "model": args.model,
            "decimate_model": args.decimate_model,
            "texture_quality": args.texture_quality,
            "output_format": "GLB+FBX" if args.export_fbx else "GLB (baked PBR)",
            "mode": "DRY_RUN" if effective_dry_run else "EXECUTE_PAID_GENERATION",
            "command": cmd,
            "status": "PLANNED_ONLY",
            "cli_plan_validation": None,
        }

        if effective_dry_run:
            if cli_prefix and not args.no_cli_validate:
                rc, stdout_txt, stderr_txt = run_cli_command(cmd, timeout=60)
                parsed_plan: Optional[Dict[str, Any]] = None
                try:
                    parsed_plan = json.loads(stdout_txt.strip().splitlines()[-1]) if stdout_txt.strip() else None
                except Exception:
                    parsed_plan = None
                valid = (rc == 0) and bool(parsed_plan and parsed_plan.get("valid") is True)
                entry["status"] = "DRY_RUN_VALIDATED_PASS" if valid else "DRY_RUN_VALIDATION_FAILED"
                entry["cli_exit_code"] = rc
                entry["cli_plan_validation"] = {
                    "valid": parsed_plan.get("valid") if parsed_plan else False,
                    "resolved_model": parsed_plan.get("model") if parsed_plan else None,
                    "steps": [
                        {
                            "name": s.get("name"),
                            "endpoint": s.get("endpoint"),
                            "task_type": s.get("task_type"),
                            "face_limit": s.get("payload", {}).get("face_limit"),
                            "smart_uv": s.get("payload", {}).get("smart_uv"),
                            "bake": s.get("payload", {}).get("bake"),
                        }
                        for s in (parsed_plan.get("steps", []) if parsed_plan else [])
                    ],
                    "warnings": parsed_plan.get("warnings", []) if parsed_plan else [],
                    "errors": parsed_plan.get("errors", []) if parsed_plan else ([stderr_txt.strip()] if stderr_txt.strip() else []),
                }
                if not valid:
                    any_error = True
        else:
            rc, stdout_txt, stderr_txt = run_cli_command(cmd, timeout=args.timeout + 60)
            entry["cli_exit_code"] = rc
            if rc == 0:
                parsed_out: Optional[Dict[str, Any]] = None
                try:
                    parsed_out = json.loads(stdout_txt.strip().splitlines()[-1]) if stdout_txt.strip() else None
                except Exception:
                    parsed_out = None
                entry["status"] = "GENERATED_PASS"
                entry["result"] = {
                    "task_id": parsed_out.get("task_id") if parsed_out else None,
                    "output_dir": parsed_out.get("output_dir") if parsed_out else None,
                    "model_file": parsed_out.get("model_file") if parsed_out else None,
                    "preview": parsed_out.get("preview") if parsed_out else None,
                    "credits_consumed": parsed_out.get("credits_consumed") if parsed_out else None,
                }
            else:
                entry["status"] = "GENERATION_FAILED"
                entry["stderr_summary"] = stderr_txt.strip()[:500]
                any_error = True

        prop_results.append(entry)

    payload = {
        "generated_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "project": "FARSIDE DRIFT (PICO Space Program 2026)",
        "mode": "DRY_RUN (zero credits spent)" if effective_dry_run else "PAID_EXECUTION",
        "tripo_cli_found": cli_prefix is not None,
        "tripo_cli_version": cli_version,
        "model": args.model,
        "decimate_model": args.decimate_model,
        "out_dir": str(args.out_dir),
        "auth_presence": auth_status,
        "total_face_budget_tris": sum(HERO_PROPS[p].face_limit_tris for p in selected_ids),
        "props": prop_results,
        "overall_status": "FAIL" if any_error else "PASS",
    }

    if not effective_dry_run:
        manifest_path = args.out_dir / "tripo_hero_props_manifest.json"
        manifest_path.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    if args.json:
        print(json.dumps(payload, ensure_ascii=False, indent=2))
        return 1 if any_error else 0

    sep = "=" * 78
    print(sep)
    print("FARSIDE DRIFT — TRIPO H3.5 HERO PROPS PIPELINE WRAPPER")
    print(sep)
    print(f"Execution Mode  : {payload['mode']}")
    print(f"Tripo CLI       : {'found' if cli_prefix else 'MISSING'} (version={cli_version or 'N/A'})")
    print(f"Model / Retopo  : {args.model} -> decimate {args.decimate_model} (smart_uv=true, bake=true)")
    print(f"Output Dir      : {args.out_dir}")
    print(
        f"Auth Presence   : TRIPO_API_KEY_set={auth_status['env_TRIPO_API_KEY_set']}, "
        f"~/.tripo_exists={auth_status['local_tripo_dir_present']} (values NEVER printed)"
    )
    print(f"Total Tri Cap   : {payload['total_face_budget_tris']:,} tris across {len(selected_ids)} hero props")
    print(sep)

    for item in prop_results:
        print(f"\n[{item['status']}] {item['prop_id']} — {item['display_name']}")
        print(f"  UE Binding   : {item['ue_actor_binding']} -> {item['target_ue_content_path']}")
        print(
            f"  Budget/Spec  : <= {item['face_limit_tris']:,} tris | height ~{item['target_height_cm']:.0f} cm | "
            f"{item['output_format']}"
        )
        if item.get("cli_plan_validation"):
            val = item["cli_plan_validation"]
            steps_desc = " -> ".join(f"{s['name']}({s['task_type']})" for s in val["steps"])
            print(f"  CLI Dry-Run  : valid={val['valid']} | wire_model={val['resolved_model']} | chain={steps_desc}")
            if val["warnings"]:
                print(f"  Warnings     : {val['warnings']}")
            if val["errors"]:
                print(f"  Errors       : {val['errors']}")
        elif item.get("result"):
            res = item["result"]
            print(
                f"  Generated    : task_id={res['task_id']} | model_file={res['model_file']} | "
                f"credits={res['credits_consumed']}"
            )
        if item.get("stderr_summary"):
            print(f"  Stderr       : {item['stderr_summary']}")

    print("\n" + UE55_IMPORT_CHECKLIST)
    if effective_dry_run:
        print("\n[SAFE DRY-RUN COMPLETE] Zero network calls made, zero credits spent.")
        print("To execute paid generation on Tripo H3.5, re-run explicitly with:")
        print("  python3 scripts/tripo_generate_hero_props.py --execute-paid-generation")
    return 1 if any_error else 0


if __name__ == "__main__":
    sys.exit(main())
