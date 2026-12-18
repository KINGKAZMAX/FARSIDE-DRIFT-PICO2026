# 03 — UE 5.5 OpenXR Architecture & Cross-Platform Build Engineering (`FARSIDE DRIFT`)

> **Competition**: PICO Space Program 2026 (China Region) — 沉浸内容创作 · Unreal OpenXR SDK (PICO OS 6 / PICO 4 Ultra / Full Space Immersive VR)  
> **Title**: *FARSIDE DRIFT*  
> **Historical Work Disclosure**: Upgraded & refactored from the award-winning original work **《望宇逐月 Cosmic Embodiment》 (`SpaceVR_ShouBing` / `MOON GAZING`)**, 第十三届全国大学生数字媒体科技作品及创意竞赛全国总决赛三等奖（国际赛，2025-10，证书号 `2025238693`，蔡智鑫第一作者排名第 1）。Original UE 5.5 source at `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject` is **NEVER modified**; all competition work executes exclusively inside the isolated Windows working copy `G:\PICO_Moon_2026`.  
> **Verification Honesty Notice**: All C++ modules in `ue_upgrade/Source/FarsideDriftCore/` are authored for strict UE 5.5 IWYU compilation on both Win64 and Android ARM64 Vulkan. Native compilation, packaged execution, FPS/frame-time telemetry, 30-minute soak execution, and PICO 4 Ultra headset tests are explicitly tracked as **`[PENDING WINDOWS EXECUTION]`** or **`[PENDING HEADSET TEST]`** until run on the target Windows + UE 5.5 + PICO hardware environment.

---

## 1. Architectural Goals & Design Principles

*FARSIDE DRIFT* transforms the original exhibition prototype into a resilient, zero-dependency, dual-mode (PICO OpenXR VR + Desktop `-nohmd` KB/M) spacecraft piloting and lunar farside survival-exploration application:

1. **Pure UE 5.5 Standard OpenXR Surface**: `FarsideDriftCore` depends **exclusively** on built-in UE 5.5 modules (`Core`, `CoreUObject`, `Engine`, `InputCore`, `HeadMountedDisplay`, `XRBase`, `UMG`, `Slate`, `SlateCore`, `Json`, `JsonUtilities`, `AudioMixer`, `RenderCore`, `RHI`). Zero proprietary vendor C++ headers are hard-linked, guaranteeing clean compilation across PICO OS 6 OpenXR, SteamVR/PC OpenXR, and `-nohmd` Win64 desktop QA.
2. **Drop-In Playability Over Existing Assets**: Dropping `AFarsideDriftGameMode` onto `SCI_FI_Moon_Base/Maps/SpaceVR.umap` or `Brushify/Maps/Moon/Moon.umap` (or even an empty verification map) automatically probes the lunar terrain surface, anchors the landing zone, spawns missing mission actors (`RELAY_ALPHA`, `RELAY_BETA`, `RELAY_GAMMA`, `AFarsideSpaceMailbox`), attaches procedural fallback visuals + diegetic 3D spatial panels + 3D spatialized procedural audio, and places `AFarsideCockpitPawn` in orbital descent approach.
3. **Comfort-First VR Engineering**:
   - Seated cockpit uses `EHMDTrackingOrigin::Local`; standing 1/6G EVA switches seamlessly to `EHMDTrackingOrigin::LocalFloor`.
   - Dynamic camera comfort vignette (`PostProcessSettings.VignetteIntensity`) scales continuously from ship angular speed & RCS thrust impulse, plus transient pulse during EVA snap turns (`30 deg` default, toggleable to smooth turn).
   - Multi-window diegetic spatial UI (3 curved cockpit telemetry windows + EVA wrist display + Space Mailbox dual terminal/letter panels) avoids face-locked 2D screen-space HUD eye strain.
4. **Atomic Persistence & Deterministic 30-Minute Soak Verification**:
   - Save slot `FarsideDrift_Slot0` uses staging write (`FarsideDrift_Slot0_Temp`) -> CRC32 readback validation -> backup snapshot (`FarsideDrift_Slot0_Backup`) -> primary commit -> post-commit readback verification via `UGameplayStatics::SaveDataToSlot` / `LoadDataFromSlot` (`ISaveGameSystem`), which is sandbox-safe on both Win64 and Android 12+/PICO OS 6.
   - Built-in `UFarsideSoakTestSubsystem` activates via `-FarsideSoakTest [-SoakMinutes=30] [-SoakQuitOnComplete]` to continuously exercise every mission state, all 3 endings, pawn transitions, and atomic save/load round-trips while emitting structured JSONL telemetry and atomic summary reports.

---

## 2. Module & C++ Class Dependency Graph

```mermaid
flowchart TD
    BuildCS["FarsideDriftCore.Build.cs<br/>(UE 5.5 IWYU / Primary Auto-Detect)"] --> Module["FarsideDriftCoreModule<br/>(LogFarsideDrift + Module Registration)"]
    Types["FarsideDriftTypes.h<br/>(Enums, Telemetry/Letter/Soak Structs, Helpers)"]

    Types --> SaveGame["UFarsideDriftSaveGame<br/>(Schema v1 + CRC32 Integrity)"]
    Types --> GI["UFarsideDriftGameInstance<br/>(State Machine + Atomic Save/Load + Delegates)"]
    SaveGame --> GI

    Types --> Cockpit["AFarsideCockpitPawn<br/>(6-DOF Inertia, 3 Spatial Panels, Comfort Vignette, RCS Audio)"]
    Types --> EVA["AFarsideEVACharacter<br/>(1/6G Gravity, Jetpack, Wrist HUD, Snap-Turn, Interact Trace)"]
    Types --> Beacon["AFarsideRelayBeacon<br/>(Alpha/Beta/Gamma States, Dish Align, Spatial Sonar)"]
    Types --> Mailbox["AFarsideSpaceMailbox<br/>(Packet Select, L2 Light-Delay Bounce, Earth Reply, Endings A/B/C)"]

    GI --> Cockpit
    GI --> EVA
    GI --> Beacon
    GI --> Mailbox

    Cockpit --> GM["AFarsideDriftGameMode<br/>(Terrain Probe, Auto-Spawn, Cockpit <-> EVA Possession)"]
    EVA --> GM
    Beacon --> GM
    Mailbox --> GM
    GI --> GM

    GM --> Soak["UFarsideSoakTestSubsystem<br/>(UGameInstanceSubsystem + FTickableGameObject)<br/>30-Min Automated Loop -> Saved/SoakTest/*.jsonl & summary.json"]
    GI --> Soak
```

### 2.1 Primary vs Secondary Module Coexistence Strategy

Because *FARSIDE DRIFT* overlays `ue_upgrade/Source/FarsideDriftCore/` onto the existing `SpaceVR.uproject`, `FarsideDriftCore.Build.cs` automatically inspects `Source/SpaceVR/SpaceVR.Build.cs` at Unreal Build Tool (UBT) generation time:

| `Source/` Layout in `G:\PICO_Moon_2026` | Auto-Defined Macro | Macro Expanded in `FarsideDriftCoreModule.cpp` | Result |
| :--- | :--- | :--- | :--- |
| `Source/FarsideDriftCore/` is the **sole** C++ module | `FARSIDEDRIFT_IS_PRIMARY_MODULE=1` | `IMPLEMENT_PRIMARY_GAME_MODULE(FFarsideDriftCoreModule, FarsideDriftCore, "FarsideDriftCore")` | Clean standalone primary game module; zero missing-entry linker errors. |
| Sibling `Source/SpaceVR/SpaceVR.Build.cs` exists | `FARSIDEDRIFT_IS_PRIMARY_MODULE=0` | `IMPLEMENT_GAME_MODULE(FFarsideDriftCoreModule, FarsideDriftCore)` | Clean secondary gameplay module; zero duplicate `GInternalProjectName` linker collisions. |

### 2.2 Mission State Machine (`EFarsideMissionPhase`)

```mermaid
stateDiagram-v2
    [*] --> OrbitalWake
    OrbitalWake --> DriftBlackout : Farside radio shadow
    DriftBlackout --> ManualLanding : Landing radar lock
    ManualLanding --> CrashRetry : Touchdown speed > 8.5 m/s
    CrashRetry --> OrbitalWake : Press [R] / Grip retry
    ManualLanding --> LunarEVA : Safe touchdown (<= 8.5 m/s) + Disembark [F]
    LunarEVA --> RelayRepair : Begin aligning first beacon
    RelayRepair --> SpaceMailboxDispatch : All 3 relays ONLINE (Alpha/Beta/Gamma)
    SpaceMailboxDispatch --> EarthReplyReceived : L2 Halo light-delay bounce (4.2s)
    EarthReplyReceived --> EndingReturn : Packet 1 (Seismic Core) -> Return Burn Ascent
    EarthReplyReceived --> EndingWatch : Packet 2 (Outpost Archive) -> Farside Watch
    EarthReplyReceived --> EndingDrift : Packet 3 (Black-Box Distress) -> Drift Rescue
    EndingReturn --> OrbitalWake : Clean Replay (Endings preserved)
    EndingWatch --> OrbitalWake : Clean Replay (Endings preserved)
    EndingDrift --> OrbitalWake : Clean Replay (Endings preserved)
```

---

## 3. Win64 vs Android ARM64 Vulkan OpenXR Build Matrix

| Build Dimension | Win64 Desktop / PCVR (`Development` / `Shipping`) | Android ARM64 PICO OS 6 / PICO 4 Ultra (`Development` / `Shipping`) |
| :--- | :--- | :--- |
| **UE Engine Version** | Unreal Engine 5.5 (`D:\Program Files\Epic Games\UE_5.5`) | Unreal Engine 5.5 (`D:\Program Files\Epic Games\UE_5.5`) |
| **Target Architecture** | `Win64` (`x86_64`) | `Android` (`arm64-v8a`, `ASTC` texture format) |
| **Graphics API / RHI** | DirectX 12 (`D3D12`) / Vulkan fallback | **Vulkan Mobile** (`bSupportsVulkan=True`, `bBuildForVulkan=True`, `bBuildForES31=False`) |
| **Android SDK / NDK** | N/A | Android API 32–34 (`minSdkVersion=29`, `targetSdkVersion=34` for PICO OS 6), NDK r25b / r26b (UE 5.5 standard) |
| **XR Runtime Plugin** | `OpenXR`, `OpenXREyeTracker` (optional), `-nohmd` supported | `OpenXR` (+ PICO OpenXR / Khronos loader manifest via Android packaging config; `bStartInVR=True` in `Config/Android/AndroidGame.ini`) |
| **Stereo Rendering** | Instanced Stereo (`vr.InstancedStereo=True`) | **Mobile Multi-View (`vr.MobileMultiView=True`)** + Instanced Stereo + Forward Shading |
| **Shading Path** | Deferred or Forward (match PICO visual parity in Forward Preview) | **Mobile Forward Renderer** (`r.MobileHDR=False` or lightweight HDR + 4x MSAA) |
| **Input Path** | Native KB/M (`WASD/QE/Space/Shift/F/R/1-3/F5/F9/Mouse`) + Gamepad + OpenXR | OpenXR MotionController (`Left`/`Right` tracking sources) + `EKeys::GetKeyDetails`-guarded bindings |
| **Audio Backend** | `AudioMixer` + Spatialized `USoundWaveProcedural` | Android AudioMixer (AAudio/OpenSL) + Spatialized 3D Attenuation |
| **SaveGame Path** | `<BuildDir>/Saved/SaveGames/FarsideDrift_Slot0.sav` | Android App-Private `ISaveGameSystem` storage (`FarsideDrift_Slot0` + `_Backup`) |
| **NVIDIA DLSS/NIS/Streamline** | Optional Win64-only (recommended disabled in competition branch for parity) | **MUST BE ISOLATED / DISABLED** (see Section 4) |
| **Build Status** | `[PENDING WINDOWS EXECUTION]` | `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]` |

---

## 4. Critical Build Trap Mitigation: Isolating Win64-Only NVIDIA Plugins

### 4.1 Root Cause Identified from Original `SpaceVR_ShouBing`

Analysis of the original `SpaceVR.uproject` and `Manifest_UFSFiles_Win64.txt` confirmed that the 2025 graduation-exhibition build enabled **7 Win64-only NVIDIA plugins**:

1. `DLSS`
2. `NIS`
3. `StreamlineCore`
4. `StreamlineDLSSG`
5. `StreamlineDeepDVC`
6. `StreamlineReflex`
7. `DLSSMoviePipelineSupport`

**Failure Mode on Android ARM64**: Attempting to run UBT/UAT `BuildCookRun -platform=Android -cookflavor=ASTC` with these plugins enabled unconditionally in `SpaceVR.uproject` causes immediate UBT failure (`Plugin 'DLSS' does not list Android in SupportedTargetPlatforms` or missing `nvngx_dlss.dll` / Win64 SDK link failures), AND bloats cooked shaders with incompatible upscaler permutations.

### 4.2 Three-Layer Isolation Strategy (In `G:\PICO_Moon_2026` Only)

1. **Layer 1 — `.uproject` Platform Allowlist (`SupportedTargetPlatforms`)**:
   In the competition working copy `G:\PICO_Moon_2026\FarsideDrift\SpaceVR.uproject`, every NVIDIA plugin entry is either set `"Enabled": false` (preferred for identical Win64/PICO visual validation) OR strictly gated to Win64 via UE 5.5's `SupportedTargetPlatforms` field (note: `TargetAllowList` restricts target *types* like `"Editor"`/`"Game"`, NOT platform names!):
   ```json
   {
     "Name": "DLSS",
     "Enabled": false,
     "SupportedTargetPlatforms": ["Win64"]
   }
   ```
   Apply the exact same `Enabled: false` + `SupportedTargetPlatforms: ["Win64"]` isolation to all 7 plugins (`DLSS`, `NIS`, `StreamlineCore`, `StreamlineDLSSG`, `StreamlineDeepDVC`, `StreamlineReflex`, `DLSSMoviePipelineSupport`), and explicitly disable default-on `AndroidFileServer` (`"Enabled": false`) for Shipping APK safety.
2. **Layer 2 — Platform INI Splits (`Config/Android/AndroidEngine.ini` + `AndroidGame.ini`)**:
   Force mobile forward rendering, Vulkan-only RHI, zero upscaler plugin hooks, and AFS Shipping disable inside `Config/Android/AndroidEngine.ini`, and place `config=Game` settings (`bStartInVR=True`, `bIsFBFoveationEnabled=True`) in `Config/Android/AndroidGame.ini` (and `bStartInVR=False` in `Config/Windows/WindowsGame.ini`).
3. **Layer 3 — C++ Module Purity (`FarsideDriftCore.Build.cs`)**:
   `FarsideDriftCore.Build.cs` has **zero** references to DLSS/NIS/Streamline or Win64-specific SDKs, and compiles identically with `FARSIDEDRIFT_ANDROID_VULKAN=1` (Android) and `FARSIDEDRIFT_ANDROID_VULKAN=0` (Win64).

---

## 5. PICO 4 Ultra / Mobile Vulkan VR Performance Budgets

> **Note**: Numbers below are engineering **design budgets/targets** for PICO 4 Ultra (Snapdragon XR2+ Gen 2, 2160×2160 per eye, PICO OS 6 OpenXR). Actual measured hardware telemetry will be populated only after execution (`[PENDING HEADSET TEST]`).

| Metric | PICO 4 Ultra Target Budget | Engineering Controls in `FARSIDE DRIFT` | Verification Status |
| :--- | :--- | :--- | :--- |
| **Refresh Rate / Frame Budget** | **72 Hz** (`<= 13.8 ms`) minimum; **90 Hz** (`<= 11.1 ms`) stretch goal | Mobile Forward Renderer + Mobile Multi-View (`vr.MobileMultiView=True`); throttled diegetic HUD text updates (`10–12.5 Hz` instead of every frame) | `[PENDING HEADSET TEST]` |
| **Draw Calls (Per Eye Stereo)** | `<= 350` draw calls (ideal `<= 250`) | Reuse `SCI_FI_Moon_Base` / `Brushify` HLOD & static instancing; cull interior props outside cockpit/outpost radius; procedural fallback meshes are minimal static primitives | `[PENDING WINDOWS EXECUTION]` |
| **Triangle Budget (Visible)** | `<= 750k` triangles in view (hero outpost + terrain + cockpit) | Aggressive LOD bias on `missiontominerva` (1501 assets) and `SCI_FI_Moon_Base` (1484 assets) — only cook referenced lunar maps (`SpaceVR.umap` / `Moon.umap`) | `[PENDING WINDOWS EXECUTION]` |
| **Anti-Aliasing & Resolution** | **4x MSAA** (`r.MSAACount=4`) + Vulkan Foveated Rendering (Fixed/Dynamic via OpenXR) | Avoid expensive TAA/TSR temporal ghosting in VR; MSAA gives crisp cockpit instrumentation text and sharp lunar crater ridges | `[PENDING HEADSET TEST]` |
| **Dynamic Point Lights** | `<= 4` overlapping dynamic movable lights in view | 1 cockpit light + 3 relay beacon status lights + 1 Space Mailbox light with bounded `AttenuationRadius` (`350–1500 cm`); primary sunlight is stationary directional light (harsh *First Man* lunar terminator shadows) | `[PENDING WINDOWS EXECUTION]` |
| **Memory Footprint (Android RSS)** | `<= 2.5 GB` active working set; `< 50 MB` drift over 30-min soak | `MissionLog` ring-buffer capped at 256 entries; EVA pawn reused across cockpit transitions instead of spawn/destroy churn; procedural audio buffers strictly gated by `GetAvailableAudioByteCount() < LowWaterBytes` | `[PENDING WINDOWS EXECUTION]` |
| **APK / OBB Package Size** | `<= 2.0 GB` (cook only required maps & asset references) | Configure `MapsToCook` strictly to competition level(s); strip unused demo maps from `Brushify`, `DynamicFlight`, `missiontominerva` | `[PENDING WINDOWS EXECUTION]` |

---

## 6. Dual-Mode Input Mapping Matrix (OpenXR VR + Desktop `-nohmd`)

All input bindings are registered natively in C++ (`AFarsideCockpitPawn::SetupPlayerInputComponent` and `AFarsideEVACharacter::SetupPlayerInputComponent`) without requiring external `InputAction` `.uasset` dependencies, ensuring immediate playability even if Blueprint input assets are not yet wired. XR keys (`MotionController_*`, `OculusTouch_*`) are checked via `EKeys::GetKeyDetails(Key).IsValid()` at runtime for zero warnings across platforms.

| Gameplay Action | Desktop KB/M (`-nohmd`) | PICO OpenXR / Touch / Gamepad |
| :--- | :--- | :--- |
| **RCS Surge / EVA Move** | `W / S / A / D` | Left Thumbstick (`X / Y`) |
| **RCS Vertical Thrust** | `E` (Up) / `Q` (Down) | Right Thumbstick / Auto-level assist |
| **Attitude Look / Turn** | `Mouse X/Y` (`RMB` free-look in cockpit) | HMD 6-DOF Head Tracking + Right Thumbstick (`Snap 30°` / `Smooth`) |
| **Retro-Brake / EVA Jump & Jetpack** | `Space` | Left Trigger / `A` (`FaceButton_Bottom`) / Right Shoulder |
| **Precision SAS Dampener** | `Left Shift` | Left Grip / Left Shoulder / Right Trigger Axis |
| **Primary Interact (EVA / Relay / Mailbox / Board)** | `F` or `Left Click` (EVA) | Right Trigger / `A` Button |
| **Evidence Scan (EVA)** | `E` | Left Grip / Left Shoulder |
| **Mailbox Packet / Ending Choice 1 / 2 / 3** | `1` / `2` / `3` | `X` / `B` / `Y` (`FaceButton_Left / Top / Right`) |
| **Retry After Crash / Replay Loop** | `R` | Right Grip / `B` Button |
| **Atomic Save / Atomic Load** | `F5` / `F9` | Left `X` (Cockpit Quick Save) + Auto-Save on Touchdown & Ending |
| **Toggle Comfort Vignette / Turn Mode** | `V` / `T` | Left `Y` (Vignette Toggle) + Saved in `FarsideDrift_Slot0` |

---

## 7. Automated 30-Minute Continuous Soak Test Pipeline

To satisfy the official PICO Space Program hard admission gate (**30-minute continuous run without crash, freeze, or data loss**), `UFarsideSoakTestSubsystem` provides deterministic, reproducible execution:

### 7.1 Command-Line Invocation (Windows Execution Reference)

```bat
REM [PENDING WINDOWS EXECUTION] - Run on Windows after packaging or via UE5Editor -game
SpaceVR.exe /Game/SCI_FI_Moon_Base/Maps/SpaceVR -nohmd -FarsideSoakTest -SoakMinutes=30 -SoakQuitOnComplete -log
```

### 7.2 Exercised Gameplay & Persistence Loop (Every ~35–45s Cycle)

1. `OrbitalWake` -> `DriftBlackout`: Injects live Newtonian RCS thrust & attitude damping into `AFarsideCockpitPawn`.
2. `ManualLanding`: Guides ship down to landing zone, validates safe touchdown (`CompleteSafeTouchdown`), transitions possession to `AFarsideEVACharacter` (`1/6G`).
3. `LunarEVA` -> `RelayRepair`: Walks to all 3 `AFarsideRelayBeacon` actors (`RELAY_ALPHA`, `RELAY_BETA`, `RELAY_GAMMA`), aligns each `Offline -> Aligning -> Online`, and archives evidence.
4. `SpaceMailboxDispatch` -> `EarthReplyReceived`: Rotates across all 3 evidence packets (`Cycle % 3`) to verify **Ending A (`ReturnBurn`)**, **Ending B (`StayAtOutpost`)**, and **Ending C (`EmergencyDriftRescue`)** across consecutive cycles through the full `4.2s` L2 Halo light-delay bounce.
5. **Atomic Save/Load Verification**: Executes `SaveMissionAtomic()` + `LoadMissionAtomic()` with CRC32 checksum verification on every completed cycle, then invokes `RestartMissionFromOrbit(false)` with actor reuse (verifying zero actor/memory leaks).

### 7.3 Structured Telemetry Artifacts

- `Saved/SoakTest/soak_telemetry.jsonl`: Appended every `10.0` seconds (`elapsed_seconds`, `rolling_fps`, `frame_time_ms`, `used_physical_mb`, `available_physical_mb`, `actor_count`, `phase_transition_count`, `save_load_pass_count`, `completed_cycles`, `current_phase`).
- `Saved/SoakTest/soak_summary.json`: Atomically updated (`.tmp` -> rename) with final `status` (`PASS` only when target duration completes with `error_count == 0`, `completed_cycles >= 1`, and `verified_save_load_roundtrips >= 1`), `avg_fps`, `min_fps`, `max_frame_time_ms`, `memory_growth_mb`, `peak_actor_count`, and `endings_verified`.

---

## 8. Integration Checklist for Windows UE 5.5 + PICO 4 Ultra Execution

- [ ] `[PENDING WINDOWS EXECUTION]` Copy `ue_upgrade/Source/FarsideDriftCore/` into `G:\PICO_Moon_2026\Source\FarsideDriftCore\`.
- [ ] `[PENDING WINDOWS EXECUTION]` Register `"FarsideDriftCore"` in `G:\PICO_Moon_2026\SpaceVR.uproject` and disable/isolate the 7 Win64-only NVIDIA plugins (`DLSS`, `NIS`, `Streamline*`, `DLSSMoviePipelineSupport`).
- [ ] `[PENDING WINDOWS EXECUTION]` Configure `DefaultEngine.ini` (`GameInstanceClass=/Script/FarsideDriftCore.FarsideDriftGameInstance`, `GlobalDefaultGameMode=/Script/FarsideDriftCore.FarsideDriftGameMode`).
- [ ] `[PENDING WINDOWS EXECUTION]` Compile Win64 target via `UnrealBuildTool` and verify zero C++ compile/linker errors.
- [ ] `[PENDING WINDOWS EXECUTION]` Execute 30-minute `-nohmd -FarsideSoakTest -SoakMinutes=30 -SoakQuitOnComplete` run and archive `Saved/SoakTest/soak_telemetry.jsonl` + `soak_summary.json`.
- [ ] `[PENDING WINDOWS EXECUTION]` Package Android ARM64 ASTC Vulkan APK (`BuildCookRun -platform=Android -cookflavor=ASTC -cook -build -stage -package -pak -archive`).
- [ ] `[PENDING HEADSET TEST]` Sideload APK onto PICO 4 Ultra (PICO OS 6), verify install/launch/exit/resume, 72/90Hz frame pacing, OpenXR tracking (`Local` cockpit / `LocalFloor` EVA), comfort vignette, snap-turn, 3D spatial audio, and complete playthrough of all 3 Space Mailbox endings.
