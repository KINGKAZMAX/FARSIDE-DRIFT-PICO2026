#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
FARSIDE DRIFT - Unreal Engine 5.5 Headless Editor Level Setup Script

Runs via:
    UnrealEditor-Cmd.exe "<WorkingCopy>\\SpaceVR.uproject" ^
        -ExecutePythonScript="<Repo>\\scripts\\windows\\02_editor_setup_farside_level.py" ^
        -unattended -nop4 -nosplash -NullRHI

Behavior:
  1. Opens /Game/SCI_FI_Moon_Base/Maps/SpaceVR (fallback: /Game/Brushify/Maps/Moon/Moon,
     or creates a new level if neither exists) and saves a NEW competition map
     /Game/Maps/FarsideDrift_Main. NEVER modifies or overwrites original SpaceVR.umap!
  2. Discovers existing lunar base landmarks (BP_Station_01, BP_Power_Generator,
     BP_Mining_Station, BP_Lunar_Roving_Vehicle, BP_Oxygen_Station_Wall, etc.)
     to place competition actors naturally around the moon base.
  3. Spawns (idempotently, cleaning prior FarsideAutoSetup actors on re-run):
       - 1x AFarsideCockpitPawn (orbital approach start overlooking lunar base)
       - 3x AFarsideRelayBeacon (RELAY_ALPHA, RELAY_BETA, RELAY_GAMMA)
       - 1x AFarsideSpaceMailbox (beside the main base airlock)
  4. Overrides World Settings default_game_mode to AFarsideDriftGameMode and sets
     1/6G lunar gravity (-162.0 cm/s^2).
  5. Saves /Game/Maps/FarsideDrift_Main, writes verification JSON to
     <ProjectDir>/Saved/Audit/farside_level_setup_report.json, and prints
     delimited verification JSON to stdout.

Competition : PICO Space Program 2026 (China Region) - FARSIDE DRIFT
Status      : [PENDING WINDOWS EXECUTION]
"""

from __future__ import annotations

import datetime
import json
import math
import os
import sys
from typing import Any, Dict, List, Optional, Tuple

import unreal

# ----------------------------------------------------------------------------
# Constants
# ----------------------------------------------------------------------------
SOURCE_MAP_CANDIDATES = [
    "/Game/SCI_FI_Moon_Base/Maps/SpaceVR",
    "/Game/Brushify/Maps/Moon/Moon",
]
TARGET_MAP_PACKAGE = "/Game/Maps/FarsideDrift_Main"
TARGET_MAPS_DIR = "/Game/Maps"

AUTO_SETUP_TAG = "FarsideAutoSetup"

CLASS_PATHS = {
    "game_mode": "/Script/FarsideDriftCore.FarsideDriftGameMode",
    "cockpit_pawn": "/Script/FarsideDriftCore.FarsideCockpitPawn",
    "relay_beacon": "/Script/FarsideDriftCore.FarsideRelayBeacon",
    "space_mailbox": "/Script/FarsideDriftCore.FarsideSpaceMailbox",
}

LUNAR_GRAVITY_Z = -162.0  # 1/6G (~1.62 m/s^2 = 162 cm/s^2)


# ----------------------------------------------------------------------------
# Subsystem & Vector Helpers
# ----------------------------------------------------------------------------
def get_level_editor_subsystem():
    return unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def get_editor_actor_subsystem():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def get_unreal_editor_subsystem():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def vec_to_dict(v: unreal.Vector) -> Dict[str, float]:
    return {"x": round(float(v.x), 2), "y": round(float(v.y), 2), "z": round(float(v.z), 2)}


def rot_to_dict(r: unreal.Rotator) -> Dict[str, float]:
    return {"pitch": round(float(r.pitch), 2), "yaw": round(float(r.yaw), 2), "roll": round(float(r.roll), 2)}


def compute_look_at_rotator(origin: unreal.Vector, target: unreal.Vector) -> unreal.Rotator:
    dx = float(target.x - origin.x)
    dy = float(target.y - origin.y)
    dz = float(target.z - origin.z)
    horiz = math.sqrt(dx * dx + dy * dy)
    yaw = math.degrees(math.atan2(dy, dx))
    pitch = math.degrees(math.atan2(dz, horiz)) if horiz > 1e-3 else (-89.0 if dz < 0 else 89.0)
    return unreal.Rotator(pitch=pitch, yaw=yaw, roll=0.0)


def try_set_first_property(
    obj: unreal.Object,
    candidate_names: List[str],
    value: Any,
    notes: List[str],
) -> Optional[str]:
    """Safely attempts to set the first matching UPROPERTY on a UE actor/object."""
    for prop_name in candidate_names:
        try:
            obj.set_editor_property(prop_name, value)
            return prop_name
        except Exception:
            continue
    notes.append(f"No matching UPROPERTY among {candidate_names} on {obj.get_class().get_name()} (stored via Actor Label & Tags).")
    return None


def add_actor_tags(actor: unreal.Actor, tags_to_add: List[str]) -> None:
    try:
        existing = list(actor.tags)
        existing_strs = {str(t) for t in existing}
        for t in tags_to_add:
            if t not in existing_strs:
                existing.append(unreal.Name(t))
                existing_strs.add(t)
        actor.tags = existing
    except Exception as exc:
        unreal.log_warning(f"[FarsideSetup] Could not set tags on {actor.get_name()}: {exc}")


# ----------------------------------------------------------------------------
# Landmark Discovery inside SpaceVR / Moon Base Map
# ----------------------------------------------------------------------------
def discover_lunar_landmarks(actors: List[unreal.Actor]) -> Dict[str, Dict[str, Any]]:
    """
    Locates verified SCI_FI_Moon_Base / Moon landmarks to compute grounded,
    context-aware placements for the orbital cockpit, 3 relay beacons, and Space Mailbox.
    """
    patterns = {
        "main_station": ["bp_station_01", "bp_oxygen_station_wall", "airlock", "moon_base", "station_01"],
        "power_generator": ["bp_power_generator", "power_generator", "generator"],
        "mining_station": ["bp_mining_station", "mining_station", "mining"],
        "lunar_rover": ["bp_lunar_roving_vehicle", "bp_rover_moon", "rover"],
        "floodlight": ["bp_outdoor_floodlight", "floodlight"],
        "player_start": ["playerstart"],
    }

    found: Dict[str, Dict[str, Any]] = {}
    station_positions: List[unreal.Vector] = []

    for act in actors:
        if act is None:
            continue
        try:
            label = str(act.get_actor_label()).lower()
            cls_name = str(act.get_class().get_name()).lower()
            combined = f"{label} {cls_name}"
            loc = act.get_actor_location()
        except Exception:
            continue

        for key, keywords in patterns.items():
            if any(kw in combined for kw in keywords):
                if key == "main_station":
                    station_positions.append(loc)
                if key not in found:
                    found[key] = {
                        "actor_label": str(act.get_actor_label()),
                        "class_name": str(act.get_class().get_name()),
                        "location": loc,
                    }

    # Compute base reference origin (prefer PlayerStart -> Main Station -> Centroid -> Origin)
    if "player_start" in found:
        base_origin = found["player_start"]["location"]
        anchor_source = f"PlayerStart ({found['player_start']['actor_label']})"
    elif "main_station" in found:
        base_origin = found["main_station"]["location"]
        anchor_source = f"MainStation ({found['main_station']['actor_label']})"
    elif station_positions:
        n = float(len(station_positions))
        base_origin = unreal.Vector(
            sum(p.x for p in station_positions) / n,
            sum(p.y for p in station_positions) / n,
            sum(p.z for p in station_positions) / n,
        )
        anchor_source = "StationCentroid"
    else:
        base_origin = unreal.Vector(0.0, 0.0, 120.0)
        anchor_source = "DefaultOrigin(0,0,120)"

    found["_base_origin"] = {
        "actor_label": anchor_source,
        "class_name": "ComputedAnchor",
        "location": base_origin,
    }
    return found


def compute_placement_plan(landmarks: Dict[str, Dict[str, Any]]) -> Dict[str, Dict[str, Any]]:
    base = landmarks["_base_origin"]["location"]

    # Cockpit starts in orbital descent approach overlooking the lunar base landing zone
    cockpit_loc = unreal.Vector(base.x - 6200.0, base.y - 3600.0, base.z + 2800.0)
    cockpit_rot = compute_look_at_rotator(cockpit_loc, unreal.Vector(base.x, base.y, base.z + 200.0))

    # Relay Alpha: near Power Generator landmark or North-East perimeter
    if "power_generator" in landmarks:
        pg = landmarks["power_generator"]["location"]
        alpha_loc = unreal.Vector(pg.x + 650.0, pg.y + 450.0, pg.z + 40.0)
        alpha_anchor = f"Near {landmarks['power_generator']['actor_label']}"
    else:
        alpha_loc = unreal.Vector(base.x + 2200.0, base.y + 1400.0, base.z + 60.0)
        alpha_anchor = "Base NE Perimeter Fallback"

    # Relay Beta: near Mining Station landmark or West crater rim
    if "mining_station" in landmarks:
        ms = landmarks["mining_station"]["location"]
        beta_loc = unreal.Vector(ms.x - 750.0, ms.y + 550.0, ms.z + 40.0)
        beta_anchor = f"Near {landmarks['mining_station']['actor_label']}"
    else:
        beta_loc = unreal.Vector(base.x - 2800.0, base.y + 2100.0, base.z + 80.0)
        beta_anchor = "Base West Rim Fallback"

    # Relay Gamma: near Lunar Rover / outer floodlight or South farside ridge
    if "lunar_rover" in landmarks:
        rv = landmarks["lunar_rover"]["location"]
        gamma_loc = unreal.Vector(rv.x + 600.0, rv.y - 800.0, rv.z + 40.0)
        gamma_anchor = f"Near {landmarks['lunar_rover']['actor_label']}"
    elif "floodlight" in landmarks:
        fl = landmarks["floodlight"]["location"]
        gamma_loc = unreal.Vector(fl.x + 900.0, fl.y - 900.0, fl.z + 40.0)
        gamma_anchor = f"Near {landmarks['floodlight']['actor_label']}"
    else:
        gamma_loc = unreal.Vector(base.x + 1800.0, base.y - 2900.0, base.z + 100.0)
        gamma_anchor = "Base South Ridge Fallback"

    # Space Mailbox: immediately beside Main Base Airlock / Station entrance
    if "main_station" in landmarks:
        st = landmarks["main_station"]["location"]
        mailbox_loc = unreal.Vector(st.x + 480.0, st.y + 260.0, st.z + 40.0)
        mailbox_anchor = f"Main Base Airlock ({landmarks['main_station']['actor_label']})"
    else:
        mailbox_loc = unreal.Vector(base.x + 450.0, base.y + 220.0, base.z + 40.0)
        mailbox_anchor = "Base Airlock Fallback"

    mailbox_rot = compute_look_at_rotator(mailbox_loc, unreal.Vector(base.x, base.y, mailbox_loc.z))

    return {
        "cockpit": {
            "label": "Farside_Orbital_CockpitPawn",
            "location": cockpit_loc,
            "rotation": cockpit_rot,
            "anchor": f"Orbital Approach above {landmarks['_base_origin']['actor_label']}",
        },
        "relays": [
            {
                "relay_id": "RELAY_ALPHA",
                "display_name": "ALPHA RIDGE RELAY",
                "evidence_id": "EVIDENCE_SEISMIC_ALPHA",
                "evidence_desc": "Farside mantle tremor recording from Alpha Power Array",
                "harmonic_hz": 240.0,
                "label": "Farside_RelayBeacon_ALPHA",
                "location": alpha_loc,
                "rotation": compute_look_at_rotator(alpha_loc, base),
                "anchor": alpha_anchor,
            },
            {
                "relay_id": "RELAY_BETA",
                "display_name": "BETA MINING RELAY",
                "evidence_id": "EVIDENCE_OUTPOST_BETA",
                "evidence_desc": "Outpost telemetry & deep-sky quiet zone archive from Beta Mining Ridge",
                "harmonic_hz": 320.0,
                "label": "Farside_RelayBeacon_BETA",
                "location": beta_loc,
                "rotation": compute_look_at_rotator(beta_loc, base),
                "anchor": beta_anchor,
            },
            {
                "relay_id": "RELAY_GAMMA",
                "display_name": "GAMMA FARSIDE RELAY",
                "evidence_id": "EVIDENCE_BLACKBOX_GAMMA",
                "evidence_desc": "Orbital descent black-box distress fragment recovered at Gamma Rim",
                "harmonic_hz": 400.0,
                "label": "Farside_RelayBeacon_GAMMA",
                "location": gamma_loc,
                "rotation": compute_look_at_rotator(gamma_loc, base),
                "anchor": gamma_anchor,
            },
        ],
        "mailbox": {
            "mailbox_id": "SPACE_MAILBOX_OUTPOST_01",
            "display_name": "Farside Space Mailbox (Outpost Airlock)",
            "label": "Farside_SpaceMailbox_Airlock",
            "location": mailbox_loc,
            "rotation": mailbox_rot,
            "anchor": mailbox_anchor,
        },
        "eva_player_start": {
            "label": "Farside_EVA_PlayerStart",
            "location": unreal.Vector(base.x + 150.0, base.y - 150.0, base.z + 110.0),
            "rotation": unreal.Rotator(0.0, 0.0, 0.0),
        },
    }


# ----------------------------------------------------------------------------
# Level Loading / Safe Cloning (Original Map Untouched!)
# ----------------------------------------------------------------------------
def prepare_target_map(report: Dict[str, Any]) -> None:
    level_subsys = get_level_editor_subsystem()
    rebuild_from_base = os.environ.get("FARSIDE_REBUILD_FROM_BASE", "0").strip() == "1"

    if not unreal.EditorAssetLibrary.does_directory_exist(TARGET_MAPS_DIR):
        unreal.EditorAssetLibrary.make_directory(TARGET_MAPS_DIR)

    target_exists = unreal.EditorAssetLibrary.does_asset_exist(TARGET_MAP_PACKAGE)

    if target_exists and not rebuild_from_base:
        unreal.log(f"[FarsideSetup] Loading existing competition map: {TARGET_MAP_PACKAGE}")
        ok = level_subsys.load_level(TARGET_MAP_PACKAGE)
        if not ok:
            raise RuntimeError(f"Failed to load existing competition map: {TARGET_MAP_PACKAGE}")
        report["source_map_used"] = TARGET_MAP_PACKAGE + " (existing competition map preserved)"
        report["map_action"] = "reopened_existing"
        return

    chosen_source = None
    for candidate in SOURCE_MAP_CANDIDATES:
        if unreal.EditorAssetLibrary.does_asset_exist(candidate):
            chosen_source = candidate
            break

    if chosen_source:
        unreal.log(f"[FarsideSetup] Cloning source map '{chosen_source}' -> '{TARGET_MAP_PACKAGE}' (original map untouched)")
        if target_exists and rebuild_from_base:
            unreal.EditorAssetLibrary.delete_asset(TARGET_MAP_PACKAGE)

        duplicated = unreal.EditorAssetLibrary.duplicate_asset(chosen_source, TARGET_MAP_PACKAGE)
        if duplicated:
            ok = level_subsys.load_level(TARGET_MAP_PACKAGE)
            if not ok:
                raise RuntimeError(f"Duplicated map could not be loaded: {TARGET_MAP_PACKAGE}")
            report["source_map_used"] = chosen_source
            report["map_action"] = "duplicated_from_source"
        else:
            # Fallback: load source read-only in memory and immediately SaveAs to TARGET_MAP_PACKAGE
            unreal.log_warning("[FarsideSetup] duplicate_asset returned False; using load_level + save_map fallback.")
            ok = level_subsys.load_level(chosen_source)
            if not ok:
                raise RuntimeError(f"Failed to load source map: {chosen_source}")
            world = get_unreal_editor_subsystem().get_editor_world()
            saved_as = unreal.EditorLoadingAndSavingUtils.save_map(world, TARGET_MAP_PACKAGE)
            if not saved_as:
                raise RuntimeError(f"Failed to save cloned map as {TARGET_MAP_PACKAGE}")
            level_subsys.load_level(TARGET_MAP_PACKAGE)
            report["source_map_used"] = chosen_source
            report["map_action"] = "saved_as_from_source"
    else:
        unreal.log_warning("[FarsideSetup] Neither SpaceVR nor Moon base map found; creating fresh competition level.")
        ok = level_subsys.new_level(TARGET_MAP_PACKAGE)
        if not ok:
            raise RuntimeError(f"Failed to create new level at {TARGET_MAP_PACKAGE}")
        report["source_map_used"] = None
        report["map_action"] = "created_new_empty_map"
        report["warnings"].append("Original SpaceVR/Moon maps not found; created blank FarsideDrift_Main level.")


def remove_prior_autosetup_actors(actor_subsys, report: Dict[str, Any]) -> int:
    removed = 0
    for act in list(actor_subsys.get_all_level_actors()):
        if act is None:
            continue
        try:
            tags_str = {str(t) for t in act.tags}
            if AUTO_SETUP_TAG in tags_str:
                actor_subsys.destroy_actor(act)
                removed += 1
        except Exception:
            continue
    report["prior_autosetup_actors_removed"] = removed
    return removed


# ----------------------------------------------------------------------------
# Main Execution
# ----------------------------------------------------------------------------
def run_setup() -> Dict[str, Any]:
    report: Dict[str, Any] = {
        "schema_version": "1.0.0",
        "timestamp_utc": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "target_map": TARGET_MAP_PACKAGE,
        "source_map_used": None,
        "map_action": None,
        "original_maps_untouched": True,
        "prior_autosetup_actors_removed": 0,
        "landmarks_discovered": {},
        "world_settings": {},
        "spawned_actors": [],
        "missing_classes": [],
        "warnings": [],
        "notes": [],
        "status": "FAILED",
    }

    # 1. Load / clone competition level safely (never touches original SpaceVR.umap)
    prepare_target_map(report)

    actor_subsys = get_editor_actor_subsystem()
    level_subsys = get_level_editor_subsystem()

    # 2. Clean prior FarsideAutoSetup actors for idempotency
    remove_prior_autosetup_actors(actor_subsys, report)

    # 3. Verify all required FarsideDriftCore C++ UClasses are compiled & loadable
    loaded_classes: Dict[str, Any] = {}
    for key, cls_path in CLASS_PATHS.items():
        uclass = unreal.load_class(None, cls_path)
        if uclass is None:
            report["missing_classes"].append(cls_path)
        else:
            loaded_classes[key] = uclass

    if report["missing_classes"]:
        raise RuntimeError(
            "Missing compiled FarsideDriftCore C++ classes: "
            + ", ".join(report["missing_classes"])
            + ". Compile <Project>Editor Win64 Development first (03_build_win64_and_pico_apk.ps1) before running 02_editor_setup_farside_level.py."
        )

    # 4. Discover lunar base landmarks in the loaded map & neutralize legacy auto-possessed pawns
    all_existing_actors = list(actor_subsys.get_all_level_actors())
    disabled_legacy_pawns: List[str] = []
    for act in all_existing_actors:
        if act is None or not isinstance(act, unreal.Pawn):
            continue
        cls_path = str(act.get_class().get_path_name())
        if cls_path.startswith("/Script/FarsideDriftCore."):
            continue
        try:
            current_possess = act.get_editor_property("auto_possess_player")
            if current_possess != unreal.AutoReceiveInput.DISABLED:
                act.set_editor_property("auto_possess_player", unreal.AutoReceiveInput.DISABLED)
                disabled_legacy_pawns.append(f"{act.get_actor_label()} ({act.get_class().get_name()})")
        except Exception:
            pass
    if disabled_legacy_pawns:
        report["notes"].append("Disabled AutoPossessPlayer on legacy level pawns: " + ", ".join(disabled_legacy_pawns))

    landmarks = discover_lunar_landmarks(all_existing_actors)
    for k, v in landmarks.items():
        report["landmarks_discovered"][k] = {
            "actor_label": v["actor_label"],
            "class_name": v["class_name"],
            "location": vec_to_dict(v["location"]),
        }

    plan = compute_placement_plan(landmarks)

    # 5. Spawn AFarsideCockpitPawn (orbital approach start)
    c_cfg = plan["cockpit"]
    cockpit_actor = actor_subsys.spawn_actor_from_class(
        loaded_classes["cockpit_pawn"],
        c_cfg["location"],
        c_cfg["rotation"],
    )
    if cockpit_actor is None:
        raise RuntimeError("Failed to spawn AFarsideCockpitPawn.")
    cockpit_actor.set_actor_label(c_cfg["label"])
    add_actor_tags(cockpit_actor, [AUTO_SETUP_TAG, "ORBITAL_COCKPIT", "FarsideCockpit"])
    try:
        cockpit_actor.set_editor_property("auto_possess_player", unreal.AutoReceiveInput.PLAYER0)
    except Exception as exc:
        report["notes"].append(f"AutoPossessPlayer set skipped on CockpitPawn: {exc}")

    report["spawned_actors"].append({
        "role": "cockpit_pawn",
        "class": CLASS_PATHS["cockpit_pawn"],
        "label": cockpit_actor.get_actor_label(),
        "anchor": c_cfg["anchor"],
        "location": vec_to_dict(cockpit_actor.get_actor_location()),
        "rotation": rot_to_dict(cockpit_actor.get_actor_rotation()),
    })

    # 6. Spawn 3x AFarsideRelayBeacon (RELAY_ALPHA, RELAY_BETA, RELAY_GAMMA)
    for r_cfg in plan["relays"]:
        relay_actor = actor_subsys.spawn_actor_from_class(
            loaded_classes["relay_beacon"],
            r_cfg["location"],
            r_cfg["rotation"],
        )
        if relay_actor is None:
            raise RuntimeError(f"Failed to spawn AFarsideRelayBeacon for {r_cfg['relay_id']}.")
        relay_actor.set_actor_label(r_cfg["label"])
        add_actor_tags(relay_actor, [AUTO_SETUP_TAG, "RELAY_BEACON", r_cfg["relay_id"]])

        set_id_prop = try_set_first_property(
            relay_actor,
            ["relay_id", "beacon_id", "node_id", "relay_name"],
            unreal.Name(r_cfg["relay_id"]),
            report["notes"],
        )
        set_name_prop = try_set_first_property(
            relay_actor,
            ["relay_display_name", "display_name", "beacon_display_name", "beacon_label"],
            r_cfg["display_name"],
            report["notes"],
        )
        set_ev_id_prop = try_set_first_property(
            relay_actor,
            ["associated_evidence_id"],
            unreal.Name(r_cfg["evidence_id"]),
            report["notes"],
        )
        set_ev_desc_prop = try_set_first_property(
            relay_actor,
            ["associated_evidence_description"],
            r_cfg["evidence_desc"],
            report["notes"],
        )
        set_freq_prop = try_set_first_property(
            relay_actor,
            ["base_harmonic_frequency_hz"],
            float(r_cfg["harmonic_hz"]),
            report["notes"],
        )

        report["spawned_actors"].append({
            "role": "relay_beacon",
            "relay_id": r_cfg["relay_id"],
            "evidence_id": r_cfg["evidence_id"],
            "harmonic_hz": r_cfg["harmonic_hz"],
            "class": CLASS_PATHS["relay_beacon"],
            "label": relay_actor.get_actor_label(),
            "anchor": r_cfg["anchor"],
            "id_property_set": set_id_prop,
            "name_property_set": set_name_prop,
            "evidence_id_property_set": set_ev_id_prop,
            "evidence_desc_property_set": set_ev_desc_prop,
            "harmonic_property_set": set_freq_prop,
            "location": vec_to_dict(relay_actor.get_actor_location()),
            "rotation": rot_to_dict(relay_actor.get_actor_rotation()),
        })

    # 7. Spawn 1x AFarsideSpaceMailbox near the main base airlock
    m_cfg = plan["mailbox"]
    mailbox_actor = actor_subsys.spawn_actor_from_class(
        loaded_classes["space_mailbox"],
        m_cfg["location"],
        m_cfg["rotation"],
    )
    if mailbox_actor is None:
        raise RuntimeError("Failed to spawn AFarsideSpaceMailbox.")
    mailbox_actor.set_actor_label(m_cfg["label"])
    add_actor_tags(mailbox_actor, [AUTO_SETUP_TAG, "SPACE_MAILBOX", m_cfg["mailbox_id"]])

    set_mb_prop = try_set_first_property(
        mailbox_actor,
        ["mailbox_id", "station_id", "terminal_id"],
        unreal.Name(m_cfg["mailbox_id"]),
        report["notes"],
    )
    report["spawned_actors"].append({
        "role": "space_mailbox",
        "mailbox_id": m_cfg["mailbox_id"],
        "class": CLASS_PATHS["space_mailbox"],
        "label": mailbox_actor.get_actor_label(),
        "anchor": m_cfg["anchor"],
        "id_property_set": set_mb_prop,
        "location": vec_to_dict(mailbox_actor.get_actor_location()),
        "rotation": rot_to_dict(mailbox_actor.get_actor_rotation()),
    })

    # 8. Ensure at least one PlayerStart exists near the base EVA airlock
    existing_starts = [
        a for a in actor_subsys.get_all_level_actors()
        if a is not None and isinstance(a, unreal.PlayerStart)
    ]
    if not existing_starts:
        ps_cfg = plan["eva_player_start"]
        ps_actor = actor_subsys.spawn_actor_from_class(
            unreal.PlayerStart,
            ps_cfg["location"],
            ps_cfg["rotation"],
        )
        if ps_actor is not None:
            ps_actor.set_actor_label(ps_cfg["label"])
            add_actor_tags(ps_actor, [AUTO_SETUP_TAG, "EVA_PLAYER_START"])
            report["spawned_actors"].append({
                "role": "player_start",
                "class": "/Script/Engine.PlayerStart",
                "label": ps_actor.get_actor_label(),
                "location": vec_to_dict(ps_actor.get_actor_location()),
                "rotation": rot_to_dict(ps_actor.get_actor_rotation()),
            })

    # 9. Configure World Settings: GameMode Override + 1/6G Lunar Gravity
    world = get_unreal_editor_subsystem().get_editor_world()
    world_settings = world.get_world_settings() if world is not None else None
    if world_settings is None:
        ws_list = [
            a for a in actor_subsys.get_all_level_actors()
            if a is not None and isinstance(a, unreal.WorldSettings)
        ]
        world_settings = ws_list[0] if ws_list else None

    if world_settings is None:
        raise RuntimeError("Could not locate AWorldSettings in active editor world.")

    world_settings.set_editor_property("default_game_mode", loaded_classes["game_mode"])
    gravity_applied = False
    try:
        world_settings.set_editor_property("global_gravity_set", True)
        world_settings.set_editor_property("global_gravity_z", LUNAR_GRAVITY_Z)
        gravity_applied = True
    except Exception as exc:
        report["warnings"].append(f"Could not set lunar global_gravity_z=-162.0: {exc}")

    verified_gm = world_settings.get_editor_property("default_game_mode")
    report["world_settings"] = {
        "default_game_mode": verified_gm.get_path_name() if verified_gm is not None else None,
        "lunar_gravity_z_applied": gravity_applied,
        "global_gravity_z": LUNAR_GRAVITY_Z if gravity_applied else None,
    }

    # 9.5. NASA Artemis / LRO & SpaceX Hard-Vacuum Optical Calibration
    # Enforce zero atmospheric haze, 12-deg grazing solar terminator shadows, and restrained vacuum fill.
    optical_cal: Dict[str, Any] = {
        "benchmark": "NASA Artemis/LRO & SpaceX HLS Vacuum Optical Physics",
        "disabled_atmosphere_or_fog": [],
        "calibrated_directional_lights": [],
        "calibrated_skylights": [],
    }
    for act in list(actor_subsys.get_all_level_actors()):
        if act is None:
            continue
        try:
            cls_name = str(act.get_class().get_name())
            if cls_name in ("ExponentialHeightFog", "SkyAtmosphere", "AtmosphericFog"):
                act.set_actor_hidden_in_game(True)
                try:
                    root_comp = act.get_editor_property("root_component")
                    if root_comp is not None:
                        root_comp.set_visibility(False, True)
                except Exception:
                    pass
                optical_cal["disabled_atmosphere_or_fog"].append(f"{act.get_actor_label()} ({cls_name})")
            elif cls_name == "DirectionalLight":
                rot = act.get_actor_rotation()
                new_rot = unreal.Rotator(pitch=-12.0, yaw=float(rot.yaw), roll=0.0)
                act.set_actor_rotation(new_rot, False)
                light_comp = act.get_editor_property("light_component")
                if light_comp is not None:
                    try:
                        light_comp.set_light_color(unreal.LinearColor(1.0, 0.99, 0.97, 1.0))
                    except Exception:
                        pass
                optical_cal["calibrated_directional_lights"].append({
                    "label": act.get_actor_label(),
                    "pitch": -12.0,
                    "yaw": round(float(rot.yaw), 2),
                })
            elif cls_name == "SkyLight":
                light_comp = act.get_editor_property("light_component")
                if light_comp is not None:
                    try:
                        cur_int = float(light_comp.get_editor_property("intensity"))
                        if cur_int > 0.15:
                            light_comp.set_intensity(0.12)
                            optical_cal["calibrated_skylights"].append({
                                "label": act.get_actor_label(),
                                "intensity_before": round(cur_int, 3),
                                "intensity_after": 0.12,
                            })
                    except Exception:
                        pass
        except Exception as exc:
            report["notes"].append(f"Optical calibration skipped on actor: {exc}")
    report["nasa_spacex_optical_calibration"] = optical_cal

    # 10. Save /Game/Maps/FarsideDrift_Main & Verify
    save_ok = level_subsys.save_current_level()
    if not save_ok:
        raise RuntimeError(f"LevelEditorSubsystem.save_current_level() failed for {TARGET_MAP_PACKAGE}.")

    report["saved_asset_exists"] = bool(unreal.EditorAssetLibrary.does_asset_exist(TARGET_MAP_PACKAGE))
    report["status"] = "SUCCEEDED" if report["saved_asset_exists"] else "FAILED"
    return report


def main() -> None:
    report: Dict[str, Any]
    exit_failed = False
    try:
        report = run_setup()
    except Exception as exc:
        exit_failed = True
        report = {
            "schema_version": "1.0.0",
            "timestamp_utc": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            "target_map": TARGET_MAP_PACKAGE,
            "status": "FAILED",
            "error": str(exc),
        }
        unreal.log_error(f"[FarsideSetup] FAILED: {exc}")

    # Persist verification JSON inside <ProjectDir>/Saved/Audit/
    try:
        saved_dir = unreal.Paths.project_saved_dir()
        audit_dir = os.path.join(saved_dir, "Audit")
        os.makedirs(audit_dir, exist_ok=True)
        out_path = os.path.join(audit_dir, "farside_level_setup_report.json")
        with open(out_path, "w", encoding="utf-8") as fh:
            json.dump(report, fh, indent=2, ensure_ascii=False)
        report["report_file_path"] = out_path
    except Exception as io_exc:
        unreal.log_warning(f"[FarsideSetup] Failed writing verification JSON file: {io_exc}")

    payload = json.dumps(report, indent=2, ensure_ascii=False)
    print("=== FARSIDE_LEVEL_SETUP_JSON_BEGIN ===")
    print(payload)
    print("=== FARSIDE_LEVEL_SETUP_JSON_END ===")

    if exit_failed:
        sys.exit(1)


if __name__ == "__main__":
    main()
