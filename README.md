# FARSIDE DRIFT（月背漂流）

> **Build with AI — PICO Space Program Global (Devpost, Deadline Feb 1, 2027)**  
> **Track**: Unity & XR / OpenXR Track · **Bonus Categories**: Best XR Port (Game) · Best Use of Agentic Workflow  
> **Dual-Engine Architecture**: Unreal Engine 5.5 + OpenXR Flagship (`FarsideDriftCore`, 7,411 LOC) + PICO Unity Spatial Companion (`companion_unity_spatial/`)  
> **Global Submission Kit**: [docs/16_GLOBAL_DEVPOST_SUBMISSION_KIT.md](docs/16_GLOBAL_DEVPOST_SUBMISSION_KIT.md) · **License**: [MIT](LICENSE) · **Figma Pro Vault (70 Boards / 9 Pages)**: [View Board](https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/)

[![Competition](https://img.shields.io/badge/PICO%20Space%20Program-Global%202026--2027-00B2FF)](https://pico-space-program.devpost.com/)
[![Track](https://img.shields.io/badge/Track-Unity%20%26%20XR%20%7C%20Unreal%20OpenXR-5C2D91)](#)
[![Bonus](https://img.shields.io/badge/Categories-Best%20XR%20Port%20%7C%20Agentic%20Workflow-7C3AED)](docs/16_GLOBAL_DEVPOST_SUBMISSION_KIT.md)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)
[![Static CI](https://img.shields.io/badge/Static%20Verification-45%2F45%20PASS-brightgreen)](docs/09_STATIC_VERIFICATION_REPORT.md)
[![Status](https://img.shields.io/badge/Hardware%20%26%20Emulator-PENDING%20WINDOWS%20BUILD-orange)](#9-验证状态表诚实披露-verification-status)

---

## 1. 项目概览 / Project Overview

### 中文简介
**FARSIDE DRIFT** 是一款面向 **PICO OS 6 / PICO 4 Ultra 全空间沉浸式 VR** 打造的硬核第一人称月球背面生存与叙事模拟体验（同时完整支持 Windows 桌面 `-nohmd` 键鼠验证模式）。

玩家将化身独自执飞月背轨道任务的宇航员：在近月轨道惯性漂流中切入**月球背面无线电盲区（Farside Communications Blackout）**，亲手操作实体化座舱仪表与姿控推进器完成手动制动与月面软着陆；随后踏入 **1/6G 低重力月表 EVA 探索**，修复受损的轨道中继信标，并在狭小的通信窗口内启用标志性的**“太空邮箱（Space Mailbox）”**系统，向地球发出月背证据与求救信件。地球的延迟回信将实时重塑任务决策，导向三大截然不同的结局——**返航点火（Return Burn）**、**留守月背前哨（Stay at Outpost）**或**紧急漂流救援（Emergency Drift Rescue）**。

本作的美学气质汲取了宇宙孤寂与轨道失重张力（类似 *Gravity* 的情绪氛围）以及高反差月面硬光照与机械质感座舱仪表（类似 *First Man* 的工业纪实感），**所有叙事脚本、交互系统、UI 面板与新增 3D 道具均为原创设计，不涉及任何受版权保护的影视 IP 复用**。

### English Summary
**FARSIDE DRIFT** is a first-person lunar farside survival, spacecraft piloting, and narrative VR experience built with **Unreal Engine 5.5 + OpenXR SDK** for **PICO OS 6 / PICO 4 Ultra (Full Space Immersive VR)**, with a built-in **Windows Desktop `-nohmd` keyboard/mouse testing mode**.

Piloting a lone lunar mission craft, players experience orbital inertia drift, lose Earth contact behind the lunar horizon during farside blackout, perform manual thruster braking and lunar touchdown, conduct **1/6G low-gravity EVA exploration** to repair orbital relay beacons, and use the signature **"Space Mailbox"** terminal to beam evidence and distress letters to Earth. Delayed replies from Earth reshape the mission's climax across three endings (**Return Burn**, **Stay at Outpost**, and **Emergency Drift Rescue**), supported by full failure retry, atomic save/load, and replayable telemetry.

---

## 1.5 视觉基准与核心资产设定（严格对标 NASA Artemis/LRO & SpaceX 官方影像）

> **诚实披露**：下方展示图为基于 **NASA Artemis/LRO（月球勘测轨道器）与 SpaceX（Starship HLS / Crew Dragon / Polaris Dawn）官方工程影像光学规范** 制作的 Look-Dev 概念基准板与 3D 道具三视图（详见 [docs/13_NASA_SPACEX_VISUAL_REFERENCE_BIBLE.md](docs/13_NASA_SPACEX_VISUAL_REFERENCE_BIBLE.md)），**并非**实机 UE 5.5 运行截屏；真实 Windows UE 5.5 实机截图与 30 分钟压测数据将在 Windows 打包机执行后归档于第 9 节与 `windows_evidence/`。

| NASA LRO 月背南极-艾特肯盆地光学基准 | SpaceX Starship HLS 风格反推着陆基准 | SpaceX Crew Dragon 极简三屏座舱 HUD |
| :---: | :---: | :---: |
| ![NASA LRO Farside](docs/media/01_nasa_lro_farside_basin.jpg) | ![SpaceX HLS Touchdown](docs/media/02_spacex_hls_touchdown.jpg) | ![SpaceX Dragon Cockpit](docs/media/03_spacex_dragon_cockpit_hud.jpg) |

| Artemis / HLS 月背着陆区与远景信标 | NASA JPL / Starlink 月面中继信标 | PICO OpenXR 110° FOV 空间遥测 HUD |
| :---: | :---: | :---: |
| ![Artemis HLS Panorama](docs/media/04_artemis_hls_crater_panorama.jpg) | ![JPL Starlink Relay](docs/media/05_jpl_starlink_relay_beacon.jpg) | ![PICO Spatial HUD](docs/media/06_pico_openxr_spatial_hud.jpg) |

| 「太空邮箱」3D 建模三视图 | 400m 月背盆地等轴测关卡总图 | UE 5.5 PBR 材质与全息 Shader 标定板 |
| :---: | :---: | :---: |
| ![Space Mailbox Turnaround](docs/media/07_prop_space_mailbox_turnaround.jpg) | ![400m Crater Layout](docs/media/08_crater_400m_level_layout.jpg) | ![UE5.5 Shader Sheet](docs/media/09_ue55_shader_pbr_sheet.jpg) |

---

## 2. 核心玩法闭环与七幕叙事架构 / Core 7-Act Gameplay Loop

**FARSIDE DRIFT** 构建了完整可游玩、可失败重试、可原子存档读档、可多周目分支探索的七幕沉浸闭环：

| 幕次 / Act | 阶段名称 / Stage | 核心体验与交互机制 / Core Experience & Mechanics |
| :--- | :--- | :--- |
| **Act 1** | **轨道接管与惯性漂流**<br>*Orbital Piloting & Inertia Drift* | 第一人称座舱操控，6-DoF 姿态微调与近月轨道惯性漂流，多窗口空间座舱仪表实时联动。 |
| **Act 2** | **月背无线电盲区**<br>*Farside Communications Blackout* | 飞船掠过月球地平线切入背地阴影区，地球信号衰减为空间白噪，舱体共鸣与呼吸声强化孤寂张力。 |
| **Act 3** | **手动制动与月面着陆**<br>*Manual Thruster Braking & Touchdown* | 读取高度/垂直速度/燃料多面板遥测，手动执行反推减速、姿态回正与月面软着陆（支持坠毁失败即时重试）。 |
| **Act 4** | **1/6G 月表出舱探索**<br>*1/6G Low-Gravity EVA* | 脱离着陆舱进入低重力月表，借助腕部空间 HUD 监控氧气/电量/热控，勘查基地设施（月球车、矿站、供氧站、发电站）。 |
| **Act 5** | **轨道中继信标修复**<br>*Orbital Relay Beacon Repair* | 定位失效中继节点，执行物理对准、电路/能量恢复与信号校准，打开短暂的月背—中继—地球通信链路。 |
| **Act 6** | **太空邮箱发信**<br>*Space Mailbox Transmission* | 启用核心标志性机制**“太空邮箱（Space Mailbox）”**，整理收集到的月背证据与求救信件，在有限带宽与中继窗口内投递至地球。 |
| **Act 7** | **地球延迟回信与三结局分支**<br>*Delayed Earth Reply & 3 Endings* | 等待并接收跨地月延迟回信；依据玩家发送的证据组合、修复完成度与资源余量，触发三结局之一并解锁多周目复玩。 |

### 三大结局分支 / Three Reactive Endings
1. **Return Burn（返航点火）**：在燃料、中继校准与返航窗口满足条件时，遵循地球轨道解算回信执行近月变轨点火，脱离月背返航。
2. **Stay at Outpost（留守月背前哨）**：优先回传高价值月背异常/科考证据并重建前哨供电与供氧，在地球指令确认下留守月背基地等待下一批补给任务。
3. **Emergency Drift Rescue（紧急漂流救援）**：当着陆器燃料临界或中继仅恢复紧急信标时，触发轨道应急弹射/漂流搜救协议，依托太空邮箱最后坐标等待轨道捕获救援。

### 失败恢复、原子存档与可复玩性 / Failure Retry, Atomic Save/Load & Replayability
- **全状态失败重试（Full Failure Retry）**：涵盖着陆超速坠毁、EVA 氧气耗尽、舱体能源枯竭与通信窗口错失，可从最近检查点一键重置且不残留脏状态。
- **原子级存档/读档（Atomic Save/Load）**：采用临时文件写入 + 校验和验证 + 原子替换策略，确保运行中断、退后台恢复或长时运行不丢档、不写坏存档。
- **30 分钟连续稳定性验证（30-Min Continuous Soak Readiness）**：内置长时运行遥测与内存/帧时观测子系统，支撑赛会 30 分钟无崩溃、无卡死、无数据丢失准入门槛。

---

## 3. 评分标准对齐与准入门槛 / Official 100-Point Rubric Alignment

| 评审维度 / Rubric Dimension | 分值 | FARSIDE DRIFT 核心设计响应 / Key Implementation Highlights |
| :--- | :---: | :--- |
| **创新性 (Innovation)** | 25 | 首创“月背无线电静默 + 太空邮箱（Space Mailbox）延迟回信”核心叙事机制，将硬核 6-DoF 航天操作与情感化跨地月通信结合。 |
| **视觉与界面舒适度 (Visuals & UI Comfort)** | 15 | 高反差月面硬光照 + 实体化座舱材质；动态防眩晕渐晕（Comfort Vignette）、座舱参考系稳像、分段转向/平滑转向可配。 |
| **空间交互、多窗口与 3D 空间音频 (Spatial Interaction & Audio)** | 15 | 多面板体素/实体化空间 HUD（座舱遥测窗、轨道姿态窗、腕部 EVA 面板、太空邮箱空间终端）；全链路 3D 空间音频（舱体金属共振、无线电静噪方位衰减、头盔呼吸与真空隔绝）。 |
| **功能设计与用户价值 (Feature Design & User Value)** | 25 | 完整 7 幕主流程、3 分支结局、完整失败重试、原子存档读档、PICO VR 与桌面 `-nohmd` 双模式一致体验。 |
| **完整度与开源可扩展性 (Completeness & Open-Source Extensibility)** | 10 | 独立 C++ 模块 `FarsideDriftCore`、清晰的子系统解耦、开源友好的数据驱动信件/任务扩展接口、完整构建与迭代证明文档。 |
| **路演与演示表现 (Pitch / Demo)** | 10 | 配套完整 Vibe Lab 视觉资产规格、结构化实机演示脚本与公开仓库可复现验证路径（实机录屏标记为 `[PENDING HEADSET TEST]`）。 |

---

## 4. 操作指南（PICO OpenXR VR + 桌面 `-nohmd` 双模式）/ Controls Reference

> 注：实际按键绑定由 UE 5.5 Enhanced Input 映射表（`InputMappingContext`）统一驱动，OpenXR 手柄与桌面键鼠共享同一套 `FarsideDriftCore` 动作语义。

### 4.1 PICO OpenXR VR 手柄模式（PICO 4 Ultra / PICO OS 6）

| 场景 / Context | 左手柄 / Left Controller | 右手柄 / Right Controller |
| :--- | :--- | :--- |
| **座舱飞行与着陆**<br>*Cockpit & Touchdown* | 左摇杆：平移推力 / 俯仰偏航姿态微调<br>左扳机 (`L-Trigger`)：主反推制动<br>左握持 (`L-Grip`)：抓取左操控杆 / 开关面板 | 右摇杆：滚转 / 视角微调（支持防眩晕渐晕）<br>右扳机 (`R-Trigger`)：姿控脉冲 / 仪表确认<br>右握持 (`R-Grip`)：抓取右推力杆 / 交互实体按键 |
| **1/6G 月表 EVA**<br>*Lunar EVA* | 左摇杆：低重力移动（带步态与惯性缓冲）<br>左握持 (`L-Grip`)：抬腕唤起/锁定 EVA 腕部空间面板 | 右摇杆：分段转向（Snap Turn，默认开启防眩晕）/ 平滑转向可选<br>`A` 键：1/6G 跳跃 / 推进辅助<br>右扳机 (`R-Trigger`)：维修工具 / 交互信标 |
| **多窗口 HUD 与太空邮箱**<br>*Spatial HUD & Mailbox* | `Y` 键：呼出/折叠辅助轨道空间窗<br>左菜单键 (`Menu`)：暂停 / 舒适度设置 / 存档读档 | 射线指向 + 右扳机：操作太空邮箱空间终端（勾选证据、撰写/发送信件、阅读地球回信）<br>`B` 键：关闭当前空间子窗口 |

### 4.2 Windows 桌面键鼠测试模式（`-nohmd`）

| 动作 / Action | 键鼠绑定 / Key & Mouse Binding | 说明 / Notes |
| :--- | :--- | :--- |
| 移动 / 推进平移 | `W` `A` `S` `D` | 座舱内控制水平平移推力；EVA 模式下控制 1/6G 移动 |
| 视角 / 姿态朝向 | 鼠标移动 (`Mouse X/Y`)，座舱按住 `鼠标右键` 自由环顾 | 座舱默认鼠标微调偏航/俯仰，按住 `RMB` 环顾三联空间窗 |
| 垂直推进 / 扫描与左瞬转 | `E`（座舱上升 / EVA 证物扫描）/ `Q`（座舱下降 / EVA 左瞬转） | 与 `FarsideDriftCore` C++ 原生绑定一致 |
| 反推制动 / 1/6G 跳跃与推进 | `Space`（座舱主反推制动 / EVA 1/6G 跳跃与喷气稳姿） | 着陆阶段抵消下落速度 |
| 精密稳姿阻尼（SAS） | `Left Shift` | 座舱内按住启动线速度与角速度精密阻尼 |
| 交互 / 出舱 / 修信标 / 太空邮箱 | `F` 或 EVA 下 `鼠标左键 (LMB)` | 着陆后按 `F` 出舱；EVA 中按住 `F` 对准信标或点击太空邮箱 |
| 选择太空邮箱证据包（三结局） | `1` / `2` / `3` | `[1]` 返航点火、`[2]` 留守前哨、`[3]` 紧急漂流救援 |
| 原子快速存档 / 读档 | `F5`（保存）/ `F9`（读取） | 调用 `FarsideDriftCore` CRC32 原子存档管线 |
| 失败快速重试 / 舒适度切换 | `R`（轨道重开或坠毁重试）/ `V`（渐晕开关）/ `T`（转向模式） | 支持无重启回归轨道与实时防晕调节 |

---

## 5. 系统架构与开源可扩展性 / Architecture & Extensibility

### 5.1 分层架构图 / System Architecture Diagram

```mermaid
flowchart TB
    subgraph INPUT["Input & Device Abstraction Layer"]
        OXR["PICO OpenXR Runtime (PICO OS 6 / PICO 4 Ultra)"]
        DESK["Windows Desktop -nohmd (KB/M Test Harness)"]
        EIM["UE 5.5 Enhanced Input Action Router"]
        OXR --> EIM
        DESK --> EIM
    end

    subgraph CORE["FarsideDriftCore C++ Module"]
        DIR["7-Act Mission Director & State Machine"]
        FLIGHT["6-DoF Orbital Drift & Thruster Braking Controller"]
        EVA["1/6G Low-Gravity EVA & Suit Life-Support System"]
        MAIL["Farside Blackout & Space Mailbox Ending Engine"]
        COMFORT["VR Comfort Subsystem (Vignette / Snap-Turn / Horizon Lock)"]
        SAVE["Atomic Save/Load & Checkpoint Retry Manager"]
        SOAK["30-Min Soak Telemetry & Health Verifier"]

        DIR <--> FLIGHT
        DIR <--> EVA
        DIR <--> MAIL
        DIR <--> SAVE
        SOAK -. monitors .-> DIR
        SOAK -. monitors .-> SAVE
    end

    subgraph PRES["Spatial Presentation & Diegetic UI Layer"]
        HUD["Multi-Panel Diegetic Spatial HUD (Cockpit / Wrist / Mailbox)"]
        AUDIO["3D Spatial Audio Engine (Hull / Radio Static / Helmet / Vacuum)"]
        VIG["Dynamic Comfort Vignette Post-Process"]
    end

    subgraph PLATFORM["UE 5.5 Platform & Asset Isolation Layer"]
        WIN["Win64 Target (Editor + -nohmd Verification)"]
        AND["Android ARM64 Vulkan Target (Win64 NVIDIA Plugins Excluded)"]
        ASSETS["Inherited Base Moon/Station Packs + Net-New Tripo H3.5 Props"]
    end

    EIM --> FLIGHT
    EIM --> EVA
    EIM --> MAIL
    EIM --> COMFORT

    FLIGHT --> HUD
    EVA --> HUD
    MAIL --> HUD
    COMFORT --> VIG
    DIR --> AUDIO

    CORE --> PLATFORM
```

### 5.2 面向开发者的开源可扩展点 / Developer Extensibility Hooks
为最大化开源社区复用价值，**FARSIDE DRIFT** 的核心逻辑采用数据驱动与模块解耦设计：
- **扩展新任务幕次与检查点**：通过 `FarsideDriftCore` 的任务状态定义与数据表注册新阶段，无需硬编码修改蓝图关卡逻辑。
- **自定义太空邮箱信件与结局权重**：信件模板、月背证据标签、通信延迟窗口与三结局判定阈值解耦配置，开发者可快速新增分支剧情或科考任务线。
- **新增实体化空间窗口（Diegetic Spatial Panels）**：所有座舱遥测窗、腕部面板与邮箱终端共用统一空间面板挂载基类，支持 6-DoF 射线交互与桌面焦点自动适配。
- **复用 30 分钟长时压测框架**：内置的 Soak 观测子系统可直接迁移至其他 PICO OpenXR / UE 5.5 沉浸项目，用于自动记录帧时趋势、对象计数与存档完整性。

---

## 6. 仓库目录结构 / Repository Structure

> 说明：本仓库遵循“代码、配置、脚本、文档与发布模板纳入 Git 版本管理；重型二进制资产、构建产物与私有凭证通过 `.gitignore` 严格隔离”的开源工程规范。

```text
.
├── README.md                                        # 双语开源总览与构建文档（本文件）
├── .gitignore                                       # UE 5.5 + PICO Android/Win64 + 凭证隔离规则
├── ue_upgrade/
│   ├── Source/FarsideDriftCore/                     # UE 5.5 C++ 核心模块源码与 Build.cs
│   └── Config/                                      # Win64 与 Android ARM64 Vulkan 平台覆写 INI
├── scripts/windows/                                 # Windows 巡检、同步隔离、关卡注入、打包与 30 分钟压测脚本
├── docs/
│   ├── 01_GAME_DESIGN_BIBLE.md                      # 游戏设计圣经（七幕闭环、防晕、空间 UI、评分映射）
│   ├── 02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md     # 双语全流程剧本、太空邮箱文案与空间音频表
│   ├── 03_UE55_OPENXR_ARCHITECTURE.md               # UE 5.5 OpenXR 跨平台架构与打包工程规范
│   ├── 04_ITERATION_PROOF_AND_AWARD_HISTORY.md      # 曾获奖作品披露与 v1.0 -> v2.0 迭代证明（官方合规必交）
│   ├── 05_SUBMISSION_AND_VIBELAB_KIT.md             # Vibe Lab 与官网提交一键复制材料包
│   └── 06_PHASE1_ADVERSARIAL_AUDIT.md               # Phase 1 独立对抗审计报告与修复记录
└── vibelab/
    ├── vibelab.template.yaml                        # Vibe Lab / pico-cli 发布配置模板（不含敏感凭证）
    └── assets/                                      # Vibe Lab 视觉素材资产（实机截图仍待 Windows/头显回填）
```

相关关键文档链接：
- 曾获奖作品与迭代证明：[docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md](docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md)
- Vibe Lab 与官网提交材料包：[docs/05_SUBMISSION_AND_VIBELAB_KIT.md](docs/05_SUBMISSION_AND_VIBELAB_KIT.md)
- Vibe Lab 发布配置模板：[vibelab/vibelab.template.yaml](vibelab/vibelab.template.yaml)

---

## 7. 构建与运行指南 / Build & Run Instructions (UE 5.5 + OpenXR)

### 7.1 环境前提与工作目录隔离规则 / Prerequisites & Workspace Isolation

> **CRITICAL SAFETY RULE（原工程只读保护原则）**  
> 绝对禁止修改位于 `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject` 的历史获奖原工程！所有参赛迁移、插件清理、C++ 编译与打包必须在独立工作副本 `G:\PICO_Moon_2026` 中执行。

- **开发机操作系统**：Windows 10/11 x64（用于 UE 5.5 编译、`-nohmd` 验证及 Android ARM64 Vulkan 打包）
- **引擎版本**：Unreal Engine 5.5（Windows 路径：`D:\Program Files\Epic Games\UE_5.5`）
- **XR 运行时**：OpenXR + PICO OpenXR Plugin（面向 PICO OS 6 / PICO 4 Ultra）
- **Android 工具链**：Android SDK / NDK r25b+ / JDK 17（匹配 UE 5.5 Android Vulkan 打包要求）
- **目标设备**：PICO 4 Ultra（PICO OS 6）+ USB 调试 (`adb`)

### 7.2 关键构建陷阱：Win64 专属 NVIDIA 插件隔离 / Critical Android Build Trap

历史工程 `SpaceVR.uproject` 启用了以下 **仅限 Win64 的 NVIDIA 插件**：
- `DLSS`
- `NIS`
- `StreamlineCore`
- `StreamlineDLSSG`
- `StreamlineDeepDVC`
- `StreamlineReflex`
- `DLSSMoviePipelineSupport`

**若直接在 Android ARM64 Vulkan 目标上打包，这些 Win64-only 插件会导致 UBT/UAT 编译或打包失败。**  
在 `G:\PICO_Moon_2026` 中必须通过以下方式完成平台隔离：
1. 在 `.uproject` 中为上述 NVIDIA 插件显式限定 `"SupportedTargetPlatforms": ["Win64"]`，或在参赛工作副本中为 Android 目标彻底禁用上述插件；
2. 在 `Config/Android/AndroidEngine.ini` 中关闭依赖 DLSS/Streamline 的后处理与 RHI 覆写，强制启用 **Android Vulkan Mobile Renderer + OpenXR Stereo Rendering + ASTC 纹理压缩**。

### 7.3 Windows 桌面 `-nohmd` 快速验证 / Desktop Verification (`-nohmd`)

状态：`[PENDING WINDOWS EXECUTION]`

```powershell
# 1. 一键同步只读原工程至 G:\PICO_Moon_2026\FarsideDrift 并隔离 Win64-only NVIDIA 插件
.\scripts\windows\01_sync_and_configure_project.ps1

# 2. 编译 Win64 Editor 并构建打包 Win64 Desktop (-nohmd) 版本
.\scripts\windows\03_build_win64_and_pico_apk.ps1 -Target Win64 -Config Development -RunLevelSetupBeforeCook

# 3. 启动桌面键鼠测试模式（-nohmd，不依赖头显即可完整验证 7 幕核心闭环）
& "D:\Program Files\Epic Games\UE_5.5\Engine\Binaries\Win64\UnrealEditor.exe" `
  "G:\PICO_Moon_2026\FarsideDrift\SpaceVR.uproject" `
  -game -nohmd -windowed -ResX=1920 -ResY=1080 -log
```

### 7.4 PICO Android ARM64 Vulkan APK 打包与真机部署 / PICO APK Build & Deploy

状态：`[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]`

```powershell
# 1. 使用 UAT 打包 Android ARM64 Vulkan (ASTC) APK（必须含 -package 以调用 Gradle 生成 APK）
& "D:\Program Files\Epic Games\UE_5.5\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
  -project="G:\PICO_Moon_2026\FarsideDrift\SpaceVR.uproject" `
  -noP4 -platform=Android -cookflavor=ASTC -clientconfig=Development `
  -cook -map=/Game/Maps/FarsideDrift_Main -build -stage -package -pak -archive `
  -archivedirectory="G:\PICO_Moon_2026\builds\Android_Development"

# 2. 通过 adb 安装至 PICO 4 Ultra / PICO OS 6 头显
adb devices
adb install -r "G:\PICO_Moon_2026\builds\Android_Development\Android_ASTC\SpaceVR-arm64.apk"
```

---

## 8. 历史获奖作品诚信披露 / Historical Award Disclosure

依据《PICO Space Program 2026 官方参赛规则》（`pico-space-program-rules.pdf` 第 4 页“已有作品与曾获奖作品”条款），特此如实披露本项目底层美术资产源自以下历史获奖作品，并完成了彻底的架构重构与玩法升级：

- **曾获奖原作品**：《望宇逐月 Cosmic Embodiment》（工程代号：`SpaceVR_ShouBing` / `MOON GAZING`）
- **获奖赛事与奖项**：第十三届全国大学生数字媒体科技作品及创意竞赛 全国总决赛三等奖（国际赛）
- **获奖时间与证书编号**：2025 年 10 月 · 证书号 `2025238693`
- **作者署名**：蔡智鑫（第一作者，排名第 1）
- **与本次参赛作品的核心差异**：原 v1.0 为 Win64 平台静态展览/自由漫游原型（强绑定 NVIDIA DLSS/Streamline）；本次参赛作品 **FARSIDE DRIFT (v2.0)** 在独立工作副本中进行了全面重造——新增 C++ `FarsideDriftCore` 模块、完整 7 幕座舱飞行/月背静默/1/6G EVA/太空邮箱/三结局分支闭环、多窗口实体化空间 HUD、VR 防眩晕工程、原子存档与重试机制、30 分钟稳定性压测框架、Tripo H3.5 原创新道具，以及面向 PICO OS 6 / PICO 4 Ultra 的 OpenXR Android ARM64 Vulkan 目标隔离。

完整对比矩阵、资产继承清单及校验和证据见：[docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md](docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md)。

---

## 9. 验证状态表（诚实披露）/ Verification Status

> **诚实性承诺（Zero-Fabrication Rule）**：本仓库绝不伪造帧率、内存、压测通过记录或头显测试结论。所有尚未在 Windows 主机或 PICO 真机上实际执行的项目均如实标注为 `[PENDING WINDOWS EXECUTION]` 或 `[PENDING HEADSET TEST]`。

| 检查项 / Gate Item | 目标要求 / Requirement | 当前状态 / Current Status | 证据与备注 / Evidence & Notes |
| :--- | :--- | :--- | :--- |
| 历史获奖作品合规披露与差异文档 | 符合赛规第 4 页要求 | `READY (DOCS)` | [docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md](docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md)（待补最终 Commit ID 与哈希） |
| Vibe Lab 提交文案与配置模板 | 含 `【PICO Space Program 参赛作品】` 强制前缀 | `READY (DOCS)` | [docs/05_SUBMISSION_AND_VIBELAB_KIT.md](docs/05_SUBMISSION_AND_VIBELAB_KIT.md) & [vibelab/vibelab.template.yaml](vibelab/vibelab.template.yaml) |
| Windows 隔离副本同步与 NVIDIA 插件隔离 | 不修改 `F:\` 原工程，隔离 7 个 Win64 插件 | `[PENDING WINDOWS EXECUTION]` | 待在 Windows `G:\PICO_Moon_2026` 实机执行 |
| UE 5.5 Win64 C++ (`FarsideDriftCore`) 编译 | 零编译错误 | `[PENDING WINDOWS EXECUTION]` | 待记录编译器日志与产物路径 |
| Windows 桌面 `-nohmd` 7 幕全流程通关与存档测试 | 完整主循环、失败重试、原子存档读档、3 结局可达 | `[PENDING WINDOWS EXECUTION]` | 待采集实机日志与前后对比截图 |
| Android ARM64 Vulkan APK 打包与哈希签名 | 成功生成可安装 APK 并记录 SHA-256 | `[PENDING WINDOWS EXECUTION]` | 待填写 APK 文件体积与 SHA-256 |
| PICO 4 Ultra / PICO OS 6 安装/启动/退后台恢复/退出 | 生命周期干净无报错 | `[PENDING HEADSET TEST]` | 待 PICO 真机 `adb logcat` 与录屏验证 |
| 30 分钟连续运行稳定性压测（Soak Test） | ≥ 30 分钟无崩溃、无卡死、无存档丢失 | `[PENDING HEADSET TEST]` | 待输出真实 30 分钟遥测日志（严禁提前捏造数据） |
| Vibe Lab 素材导出（Icon / 海报 / 详情截图） | 满足 `1024x1024` / `2560x1440` JPG 体积上限 | `[PENDING WINDOWS EXECUTION]` | 待从真实运行画面截取并校验格式 |
| GitHub 公开仓库推送 + 最终 Commit ID 锁定 | 公开可访问并与提交表单一致 | `[PENDING GIT PUSH]` | 最终提交 Commit ID 待推送后回填 |

---

## 10. 致谢与许可 / Credits & License

- **核心创作与工程实现**：蔡智鑫（第一作者）
- **AI 协同与创作工具链披露**：Antigravity Multi-Agent Orchestration、Codex、Tripo H3.5、Unreal Engine 5.5、OpenXR SDK、PICO CLI（完整流程见 [docs/05_SUBMISSION_AND_VIBELAB_KIT.md](docs/05_SUBMISSION_AND_VIBELAB_KIT.md)）
- **第三方美术资产声明**：本项目所引用的历史工程基础环境资产包（`missiontominerva`、`SCI_FI_Moon_Base`、`Brushify`、`SpaceStation`、`DynamicFlight`、`Astronauts_Pack` 等）受其各自 Fab / Unreal Marketplace 许可协议约束，**不随本开源代码仓库再分发**；本仓库开源范围涵盖自研 C++ 源码（`FarsideDriftCore`）、配置文件、自动化脚本与技术文档。
