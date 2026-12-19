# 16 — PICO Space Program Global (Devpost) Submission Kit & Strategic Playbook

> **Competition**: **Build with AI — PICO Space Program (Global)**  
> **Official Portal**: https://picospaceprogram.com/  
> **Devpost Submission Hub (ONLY official submission venue — NO Vibe Lab required!)**: https://pico-space-program.devpost.com/  
> **Official Discord (mandatory before submission)**: https://discord.gg/bzUNtFRZa6  
> **Perks & AI Credits Portal**: https://app.picospaceprogram.com/  
> **Official Deadline**: **February 1, 2027 12:00 PM PST (Feb 2, 2027 @ 04:00 AM GMT+8)** — *44 days remaining from Dec 20, 2026*  
> **Prize Pool**: **$51,000 USD Devpost Official Rules cash pool (33 awards; marketing banner $65k) + $100,000 in Claude / Tripo / Visko AI credits & Mac Mini on Portal + Top 20 Finalists invited to San Jose, Silicon Valley (Feb 2027)**  
> **Judging Rubric**: **4 × 25%** — Innovation & Creativity (25%) · Spatial Experience Design (25%) · Technical Implementation (25%) · Polish & Presentation (25%)  
> **Devpost 3:2 Cover Thumbnail Ready**: [docs/media/devpost_cover_1500x1000.jpg](media/devpost_cover_1500x1000.jpg) (`1500×1000`, 488 KB)  
> **Full Legal & Dual-Submission Analysis**: [docs/17_GLOBAL_RULES_AND_DUAL_SUBMISSION_STRATEGY.md](17_GLOBAL_RULES_AND_DUAL_SUBMISSION_STRATEGY.md)  
> **Public GitHub Repo**: https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026 (MIT Licensed)  
> **Live Figma Pro Board (70/70 Verified Boards / 9 Pages)**: https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/

---

## 1. CRITICAL ELIGIBILITY & TRACK STRATEGY (Verified Live from Devpost)

### 1.1 Geographic Eligibility Gate (MUST PLAN EARLY)
Per the live Devpost overview (`WHO CAN JOIN`):
- **Solo-Eligible Jurisdictions (18+)**: US, Canada (excl. Quebec), EU/EEA, UK, Switzerland, Türkiye, Albania, Andorra, Armenia, Bosnia and Herzegovina, Georgia, Kosovo, Moldova, Monaco, Montenegro, North Macedonia, San Marino, Serbia, and Ukraine.
- **If residing outside those countries (e.g., Mainland China)**:
  > *"Live somewhere else? **You can join a team with eligible participants. The team's representative must be eligible, and prizes go to eligible members only.** Perks like AI credits are open to everyone, except sanctioned regions."*
- **Actionable Solution**:
  1. Immediately sign in to **`app.picospaceprogram.com`** with GitHub (`KINGKAZMAX`) to claim developer badges and unlock **free Claude, Tripo, and Visko AI credits** (open globally outside sanctioned regions!).
  2. Join the **PICO Developer Discord** (mandatory before submission) and pair with **1 eligible collaborator / student teammate** in the US, UK, EU, or Canada as the team's eligible representative — if all teammates are university students/researchers (18+), the team ALSO qualifies for the **University Cup (`Best Student/Lab/Uni/Club Project`)**!

### 1.2 Optimal Track & Bonus Category Placement
| Target Track / Award Category | Eligibility Fit for **FARSIDE DRIFT** | Strategic Notes |
| :--- | :---: | :--- |
| **Main Track: Unity & XR Track** (`Unity & C# recommended; other game engines building for PICO allowed`) | **STRONG FIT** | Submit dual-verified architecture: flagship **UE 5.5 + OpenXR Android ARM64 Vulkan APK** + playable **PICO Unity Spatial / OpenXR companion (`companion_unity_spatial/`)** tested inside the **Official PICO Emulator** (*Devpost explicitly states: "No headset needed — test everything in the PICO emulator"*). |
| **Bonus: Best XR Port — Game** *(Existing XR apps ported/upgraded to PICO after Nov 18, 2026)* | **100% TEXTBOOK MATCH** | Directly rewards porting & dramatically upgrading our prior PCVR graduation work *Cosmic Embodiment* (《望宇逐月》, National 3rd Prize, Cert `#2025238693`, Oct 2025) into a standalone PICO OS 6 / OpenXR 7-act experience after Nov 18, 2026! *(Note: Track 1st/2nd Place are for brand-new projects only; Honorable Mentions, Best XR Port, Best Use of Agentic Workflow, Best Use of Frontier Models, and University Cup are all open to existing/ported projects!)* |
| **Bonus: Best Use of Agentic Workflow** | **100% TEXTBOOK MATCH** | Built end-to-end with multi-agent orchestration (12+ specialist & adversarial reviewer agents), PICO CLI 1.0.0, automated 45-check static CI (`verify_all_static.py`), 37 real defects caught & hot-fixed across two adversarial audit rounds, and 70 Figma Pro design/architecture boards. **Mandatory**: Devpost demo video (< 3 min) MUST explicitly show & explain our AI agent workflow! |
| **Bonus: Best Use of Frontier Models** *(Optional High-ROI Upgrade over next 44 days)* | **UPGRADE TARGET** | Wire a live Gemini / Frontier AI narrative uplink inside **VESTA-7** (onboard flight AI) and **Space Mailbox Earth Reply** so player-composed distress telemetry packets trigger dynamic, physics-consistent T+1.28s delayed Earth mission replies! |
| **Bonus: University Cup** *(if all teammates are 18+ university students/researchers)* | **ELIGIBLE WITH UNI TEAM** | Name university/lab in Devpost form. |
| **Optional 2nd Submission (Up to 5 allowed!)**: Brand-New **Native Spatial SDK (Kotlin)** App | **$10,000 1st Place Eligible** | Because Devpost allows up to **5 substantially different submissions** per participant/team, we can optionally build a brand-new Kotlin Spatial companion (**"Farside Mission Control — Live Lunar Telemetry"**) specifically targeting the **$10,000 Native Spatial SDK 1st Place** prize (new-project eligible)! |

---

## 2. HARD SUBMISSION CHECKLIST (Devpost `WHAT TO SUBMIT`)

- [x] **1. Public GitHub Code Repository with OSI License (`LICENSE`)**: `https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026` (MIT License added to root so GitHub About section displays `MIT license`!).
- [x] **2. Full English Documentation & Bilingual Parity**: English Devpost copy (below), English-first README overview, and explicit prior-work / port disclosure (`Cosmic Embodiment`, Oct 2025, Cert `#2025238693`).
- [ ] **3. Installable Release APK (GitHub Release)**: Build on Windows (`DESKTOP-CIOST8O`) via `RUN_ALL_ON_WINDOWS.ps1` (UE 5.5 ARM64 Vulkan APK) and/or Unity PICO Emulator build (`companion_unity_spatial/`), verify `aapt2` Manifest + zero-crash run on **Official PICO Emulator / PICO 4 Ultra**, and upload immutable `.apk` to GitHub Releases (`v2.0.0-global`) `[PENDING WINDOWS EXECUTION]`.
- [ ] **4. Public YouTube Demo Video (< 3 minutes, English narration/captions)**: Must show real running app on **Official PICO Emulator / PICO Platform** + explicit AI Agentic Workflow walkthrough `[PENDING WINDOWS EXECUTION & RECORDING]`.
- [ ] **5. Required Accounts & Team Setup**:
  - [ ] Join `https://pico-space-program.devpost.com/`
  - [ ] Create/verify **PICO Developer Account** (Global/ROW if required by emulator/Vibe Lab)
  - [ ] Join **PICO Developer Discord** (required before submission)
  - [ ] Register on **`https://app.picospaceprogram.com/`** with GitHub to unlock Claude/Tripo/Visko credits
  - [ ] Pair with eligible representative teammate (US/UK/EU/Canada) if competing for cash prizes from outside eligible regions.

---

## 3. READY-TO-PASTE ENGLISH DEVPOST SUBMISSION FORM COPY

### Project Title
`FARSIDE DRIFT`

### Tagline (≤ 140 chars)
`A hard sci-fi lunar farside survival & Space Mailbox VR experience ported to PICO OpenXR with a 12-agent adversarial workflow.`

### Track & Award Categories Selected
- **Track**: `Unity & XR Track` *(Unreal Engine 5.5 OpenXR flagship + Unity Spatial Shared/Full Space companion)*
- **Award Categories**: `Best XR Port — Game`, `Best Use of Agentic Workflow` *(+ `Best Use of Frontier Models` once live VESTA-7 AI uplink is integrated; + `University Cup` if student team)*

### Inspiration
What does it truly feel like to cross behind the Moon, watch Earth sink below a razor-sharp crater horizon, and lose every bar of radio signal across 384,400 kilometers of absolute vacuum?

Inspired by official **NASA Artemis / LRO** lunar farside optical photography, **SpaceX Starship HLS & Crew Dragon** minimalist aerospace avionics, and the quiet solitude of *First Man* and *Gravity*, **FARSIDE DRIFT** turns hard orbital mechanics and the **1.28-second one-way speed-of-light delay** into a tactile, emotional VR narrative built around a signature spatial mechanic: **the Space Mailbox (太空邮箱)**.

### What It Does
**FARSIDE DRIFT** is a complete 7-act, 3-ending first-person lunar survival and piloting experience built for **PICO OS 6 / PICO 4 Ultra** (with full dual-mode desktop `-nohmd` and PICO Emulator verification support):
1. **Act 1 — Orbital Wake**: Wake aboard Lander `DUSK-4` in low lunar orbit surrounded by a curved **3+1 diegetic spatial HUD** (`Win-L` 3D Navball, `Win-C` Telemetry & Controls, `Win-R` Archive & Atomic Save).
2. **Act 2 — Inertial Drift & Farside Comms Blackout**: Experience 6-DOF Newtonian drift (rate-clamped `≤ 14°/s` for zero VR motion sickness) as Earth dips below the lunar limb and live radio collapses into cosmic static.
3. **Act 3 — Manual Retro-Burn & Touchdown**: Manually balance descent throttle and vertical sink rate (`≤ 4.5 m/s` safe touchdown; full `CrashRetry` loop without losing session state).
4. **Act 4 — 1/6G Low-Gravity EVA & 3-Node Relay Repair**: Step onto the South Pole-Aitken Basin crater floor under authentic `1.62 m/s²` lunar gravity, check your wrist-mounted holographic life-support panel, and hand-align **Relay Beacons Alpha, Beta, and Gamma** while recovering 3 environmental evidence logs.
5. **Act 5 — The Space Mailbox**: Activate the lunar outpost's iconic titanium communication terminal, select your recovered evidence payload, and pull the physical transmit lever to beam a compressed distress packet via L2 relay toward Earth.
6. **Act 6 — T+1.28s Delayed Earth Reply**: Wait across real Earth-Moon light-time propagation as Home-Base decodes your evidence and replies with tailored mission options.
7. **Act 7 — Three Playable Endings**: Choose **Ending A (Orbital Return)**, **Ending B (Farside Watch)**, or **Ending C (Drift Beacon)** — backed by CRC32 atomic save/load (`.sav` + `.bak` corruption self-healing) and a built-in **30-minute continuous soak test subsystem**.

### What We Ported & Upgraded (Mandatory Existing XR App Disclosure)
**FARSIDE DRIFT (V2.0.0)** is a major engine, architecture, and gameplay port/overhaul of our prior PCVR collegiate exhibition project ***Cosmic Embodiment* (《望宇逐月》)**, which won a National 3rd Prize (International Track, Certificate `#2025238693`, Oct 2025, 1st Author: Zhixin Cai). All porting, C++ architecture, shaders, Unity Spatial companion modules, and automation were newly built during the competition window (after November 18, 2026):
- **Isolated 7 Win64-only NVIDIA plugins** (`DLSS`, `NIS`, `Streamline*`) and migrated the rendering pipeline to **OpenXR + Android ARM64 Vulkan** (`r.MobileHDR=False`, `vr.MobileMultiView=True`, `vr.InstancedStereo=False`, single-APK packaging, 6-density custom launcher icons).
- **Authored 7,411 lines of original UE 5.5 C++** (`FarsideDriftCore`, 22 files) + **2 custom mobile-Vulkan `.usf` HLSL shaders** (`FarsideHologramHUD.usf` at 0 texture fetches / <15 ALU, and `FarsideComfortVignette.usf` dynamic FOV comfort tunnel).
- **Added a PICO Unity Spatial & OpenXR Companion Module (`companion_unity_spatial/`)** demonstrating PICO OS 6 **Shared Space ↔ Full Space** transitions, curved multi-window HUDs, and Single-Pass Instanced Stereo hologram shaders.
- **Built a 100% offline playable 7-act WebGL/HUD interactive prototype (`demo/farside_drift_interactive_demo.html`)** and **10-slide interactive Pitch Deck (`demo/pitch_deck_10slides.html`)**.

### How We Built It (AI Tools, Models & Multi-Agent Workflow)
We engineered a **12+ Agent Adversarial Development Pipeline** orchestrated via **Google Antigravity (Gemini 4 Neon / Pro)** paired with **`@picoxr/pico-cli@1.0.0`**, **Google Gemini Nano Banana 3** (35 bespoke 3D prop turnarounds & NASA Artemis/SpaceX look-dev plates), **Tripo H3.5 (`tripo-cli 0.6.1`)** hero prop retopology specs (≤ 20k total tris across 3 hero props), and automated **Figma Pro** synchronization (70 structured architecture, floorplan, code diagram, and art boards across 9 pages):
- **Phase 1 (4 Parallel Engineering Agents)** authored the 7-act GDD, Space Mailbox narrative script, UE 5.5 C++ core module, and Windows build/soak PowerShell+Python automation.
- **Phase 2 (Independent Adversarial Chief Reviewer)** caught and directly hot-fixed **17 real bugs (6 P0 + 7 P1 + 4 P2)** — including missing `RunUAT -package`, multi-axis `BindAxisKey` zero-overwrite deadlocks, `config=Game` vs `*Engine.ini` VR startup traps, and double 1/6G gravity scaling.
- **Wave 2 (5 Parallel Specialist Agents + Independent Cross-Auditor)** added `.usf` shaders, the Unity Spatial companion, interactive offline demo, 45-check zero-dependency static CI (`scripts/verify_all_static.py`), and caught & hot-fixed **11 more real bugs** (including 2 P0 Unity 6 `CS0104` `UnityEngine.XR` vs `UnityEngine.InputSystem` compilation blockers and a VR comfort vignette lock bug).
- **Supervision Board (OpenXR Research Specialist + Compliance Gatekeeper + Visual QA Director)** caught & eliminated **9 additional Android/VibeLab/trademark warnings** (totaling **37 real defects caught & resolved**).

### Challenges We Ran Into
1. **Desktop-to-Standalone XR Porting Traps**: Legacy PCVR plugins (`DLSS`/`Streamline`), `AndroidFileServer` default-on conflicts, and `vr.InstancedStereo=True` conflicting with `vr.MobileMultiView=True` on Adreno Vulkan. Solved through automated `.uproject` patching, platform-split INI overrides, and automated `aapt2` AndroidManifest verification.
2. **Zero-Motion-Sickness 6-DOF Flight**: Preventing vestibular discomfort during orbital tumble and 1/6G EVA required combining a static cockpit reference cage, angular-velocity-driven parabolic FOV vignette (`120 ms` tighten / `260 ms` release), `30°` snap-turn default, and horizon locking.
3. **Cross-Engine Unity 6 Input Ambiguity**: Simultaneous `UnityEngine.XR` and `UnityEngine.InputSystem` imports triggered `CS0104` collisions on `InputDevice`/`CommonUsages`, caught by our independent adversarial auditor and resolved with explicit type aliases.

### Accomplishments That We're Proud Of
- **37 real engineering, shader, packaging, and compliance defects caught & fixed** via multi-agent adversarial review with full public audit ledgers (`docs/06`, `docs/11`, `docs/12`, `docs/15`).
- **45/45 automated static checks passing** (`scripts/verify_all_static.py`, 100% Python stdlib, 0 secrets/PII leaks).
- **70-board visual & technical portfolio** live-synced to Figma Pro alongside 35 bespoke NASA/SpaceX-calibrated concept & 3D turnaround plates.
- **Strict verification honesty**: Every static/Web verification result is transparently separated from Windows build and PICO Emulator/headset benchmarks (`[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]` until real hardware logs are attached).

### What's Next (44-Day Sprint to Feb 1, 2027)
1. Execute `RUN_ALL_ON_WINDOWS.ps1` on our RTX 4080 SUPER workstation to publish the signed **PICO Android ARM64 Vulkan APK** and **Unity PICO Emulator APK** to GitHub Releases with real 30-minute soak telemetry and GPU captures.
2. Integrate live **Frontier AI (Gemini)** narrative uplink into `VESTA-7` & `Space Mailbox` for dynamic Earth mission replies (**Best Use of Frontier Models**).
3. Record and publish the 2m50s **YouTube Demo Video** showcasing live PICO Emulator gameplay + our multi-agent PICO CLI workflow.
4. Optionally launch a second brand-new **Native Spatial SDK (Kotlin)** Mission Control submission targeting the **$10,000 Native Spatial Track**.

---

## 4. 3-MINUTE YOUTUBE DEMO VIDEO SHOTLIST (Under 180s — Mandatory for Global)

| Timecode | Duration | Visual on Screen | Spoken English Narration Hook |
| :---: | :---: | :--- | :--- |
| `0:00–0:20` | 20s | **Hook — Live PICO Emulator / VR Gameplay**: Earth dipping below the sunlit NASA-style lunar farside crater horizon; `LOS FARSIDE BLACKOUT` pulsing on the curved 3-panel HUD. | *"384,400 kilometers from Earth, behind the lunar horizon, every radio bar goes dead. Welcome to FARSIDE DRIFT."* |
| `0:20–0:55` | 35s | **Act 3–4 Gameplay**: Manual retro-burn touchdown (`≤ 4.5 m/s`), stepping into 1/6G EVA, wrist HUD check, hand-cranking Relay Beacon Alpha/Beta/Gamma to lock L2 signal. | *"Ported and rebuilt from our award-winning PCVR project into PICO OpenXR and Unity Spatial, FARSIDE DRIFT pairs zero-sickness 6-DOF piloting with 1/6G lunar EVA."* |
| `0:55–1:35` | 40s | **Signature Mechanic — Space Mailbox & 3 Endings**: Selecting recovered evidence, pulling the glowing green transmit lever, watching the `T+1.28s` light-delay waveform return an Earth reply, triggering Orbital Return / Farside Watch / Drift Beacon. | *"At the heart of the mission is the Space Mailbox — send your recovered farside evidence across real Earth-Moon light delay, and let Home-Base's reply shape three playable endings."* |
| `1:35–2:20` | 45s | **Agentic Workflow Showcase *(Required for Best Use of Agentic Workflow)***: Fast cuts of `@picoxr/pico-cli`, our 12-agent workflow, adversarial audit logs fixing 37 real bugs (`CS0104`, Vulkan Multi-View, FOV vignette lock), `verify_all_static.py` 45/45 PASS, and the 70-board Figma Pro vault. | *"Built with a 12-agent adversarial workflow and PICO CLI: specialist agents wrote 7,411 lines of UE C++, Vulkan shaders, and Unity Spatial code, while independent reviewer agents caught and fixed 37 real bugs."* |
| `2:20–2:50` | 30s | **Architecture, 30-Min Stability & Call to Action**: PICO Emulator run + CRC32 atomic save recovery + GitHub Release APK QR/link + MIT license badge. | *"Fully open-source under MIT with reproducible builds, 30-minute stability telemetry, and ready to install on PICO Emulator and PICO 4 Ultra. Thank you!"* |
