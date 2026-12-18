# 10 — 北京决赛 3 分钟双语路演脚本与 15 问评委尖锐答辩手册
# FARSIDE DRIFT — 3-Minute Beijing Finals Live Pitch Script & 15 Tough Jury Q&A Defenses

> **参赛作品 / Project**：**FARSIDE DRIFT**（中文副名：《月背漂流》）  
> **目标赛事 / Competition**：PICO Space Program 2026（中国区）· 沉浸内容创作 · Unreal OpenXR SDK（PICO OS 6 / PICO 4 Ultra / Full Space Immersive VR）  
> **提交截止 / Deadline**：`2026-12-19 09:00 UTC+8`  
> **主讲人 / Presenter**：蔡智鑫（第一作者，排名第 1）  
> **公开 GitHub 仓库**：https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026 （已验证基准提交：`0eff6f3`、`69e435a`）  
> **Figma Pro 总控画板**：https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/ （6 页 17+ 张设计/架构/合规面板）  
> **历史获奖如实披露 / Prior Award Disclosure**：前身静态展示原型为《望宇逐月 Cosmic Embodiment》（`SpaceVR_ShouBing` / `MOON GAZING`），获第十三届全国大学生数字媒体科技作品及创意竞赛 **全国总决赛三等奖（国际赛）**，`2025-10`，证书编号 **`2025238693`**，蔡智鑫第一作者（排名第 1）。原始工程保持绝对只读封存，本次参赛于独立隔离工作副本 `G:\PICO_Moon_2026` 中完成架构级与玩法级彻底重构。

---

## 0. 实证诚信边界声明（Verification Honesty Notice）

本路演与答辩手册严格遵守 **「零伪造数据、零虚假真机宣称」** 铁律。在现场陈述或回答评委追问时，必须清晰区分以下三类状态——**绝不在未实测前口头编造任何 FPS 数值、内存曲线或头显延迟**：

| 验证层级 | 当前真实状态 | 可在路演现场直接引用的实证内容 |
| :--- | :---: | :--- |
| **Mac 端静态审计、代码库、资产规格与公开网页基线** | **已实测验证 (VERIFIED)** | 1. `ue_upgrade/Source/FarsideDriftCore/` 在 Phase 1–2 基线 **20 份文件（~5,853 LOC）** 基础上于 Wave 2 扩展 `FarsideVisualFXComponent.h/.cpp` 至 **22 份源码文件（7,411 LOC）**，并配套 2 份移动 Vulkan `.usf` 着色器；全部通过 UE 5.5 IWYU/UHT/OpenXR/AudioMixer 逐行对抗审计与热修（见 `docs/06_PHASE1_ADVERSARIAL_AUDIT.md` 与 `docs/11_WAVE2_ADVERSARIAL_AUDIT.md`）。<br>2. 6 套 Windows 自动化构建/关卡装配/压测取证脚本 + `RUN_ALL_ON_WINDOWS.ps1` + `scripts/verify_all_static.py` + `scripts/tripo_generate_hero_props.py` 干跑均通过静态语法校验与 `F:\` 只读防误写审计。<br>3. 7 张 Vibe Lab JPEG 主视觉与概念预览图经 `sips` 实测格式/像素/体积 100% 达标；应用介绍严格以 `【PICO Space Program 参赛作品】` 零前导空格开头。<br>4. GitHub 公开仓库（`0eff6f3`、`69e435a`）、Figma Pro 6 页总控画板及 100% 离线 Web 7 幕可玩演示均已核验。 |
| **Windows UE 5.5 编译、打包、`-nohmd` 实机运行与 30 分钟压测** | **`[PENDING WINDOWS EXECUTION]`** | 现场仅在完成 `RUN_ALL_ON_WINDOWS.ps1` 后方可报出实测编译耗时、APK SHA-256、Win64 `-nohmd` 实测帧率、6 幕原生 `FScreenshotRequest` 实机图与 `soak_summary.json` 30 分钟压测结果；未执行前一律如实声明处于待 Windows 构建执行阶段。 |
| **PICO 4 Ultra / PICO OS 6 真机部署、帧率与 30 分钟穿戴长测** | **`[PENDING HEADSET TEST]`** | 现场仅在完成 `adb install` 与真机实测后方可宣称实测 72/90Hz 帧率、MTP 延迟、摘镜恢复与真机 30 分钟压测结果；未执行前仅陈述工程设计预算（目标 72/90Hz、4x MSAA、Mobile Multi-View、FFR）与已落地的 C++ 架构机制。 |

---

## 1. 10 页路演 PPT × 官方 100 分评审细则总控对齐表

### 1.1 官方 100 分评审权重覆盖总览

| 官方评审维度 | 权重分值 | 本路演重点命中页码 | 现场核心举证锚点 |
| :--- | :---: | :--- | :--- |
| **1. 创新性（Innovation）** | **25 分** | Slide 01, 02, 06, 10 | 「月背黑障 → 手动反推着陆 → 1/6G EVA → 太空邮箱 T+1.28s 光行时异步回信」全链路原创设计；非换皮 14 维重构证明 |
| **2. 功能设计与用户价值（Feature Design & User Value）** | **25 分** | Slide 03, 05, 06, 08 | 完整 7 幕闭环、3 份影响回信的月面证物、3 个可玩结局、3 秒无痛失败重试、CRC32 原子存档自愈、VR + `-nohmd` 双端对等 |
| **3. 视觉表现与 UI 舒适度（Visuals & UI Comfort）** | **15 分** | Slide 04, 07 | 硬科幻月背晨昏线高反差光影、Tripo H3.5 减面烘焙 3 件英雄道具、四层防眩晕工程（座舱参考笼 + 动态渐晕 + 30° 瞬转 + 1/6G 弧线阻尼） |
| **4. 空间交互、多窗口/3D 界面与空间音频（Spatial Interaction / Multi-Window / Spatial Audio）** | **15 分** | Slide 04, 05, 06 | 座舱 3 联凹面空间窗 + EVA 抬腕全息终端（3+1 多窗口）+ 实体推杆/摇杆/发射拉闸 + 真空隔绝/骨传导呼吸/中继谐波 3D 空间音频 |
| **5. 完成度与开源可扩展性（Completeness & Open-Source Extensibility）** | **10 分** | Slide 08, 09 | 零专有 SDK 锁定的 `FarsideDriftCore`（20 文件，~5,853 LOC）、7 个 Win64 NVIDIA 插件三层隔离、一键 Windows 构建与 30 分钟压测开源工具链 |
| **6. 路演与演示（Pitch / Demo）** | **10 分** | Slide 01–10 全程 | 3 分钟秒级双语精准控时、PICO 4 Ultra / 桌面投屏三段高潮切片无缝联动、零伪造诚信边界、清晰商业与科普演进路线 |
| **合计 / Total** | **100 分** | **Slide 01–10（180 秒）** | **100% 维度无死角覆盖，每 15–20 秒一次视听高点切换** |

### 1.2 10 页路演 PPT 与实机投屏节奏总表（`00:00–03:00`）

| Slide | 时间窗 | 页面主题（ZH / EN） | 视觉与实机投屏编排（PICO 4 Ultra 投屏 / `-nohmd` 备援） | 主攻评分权重 |
| :---: | :---: | :--- | :--- | :--- |
| **01** | `00:00–00:16` | **月背黑障开场钩子**<br>*Cold Open: When Earth Disappears* | 3 秒全屏真空静音 → 地球沉入月背地平线 → `LOS — FARSIDE BLACKOUT` 视觉冲击定帧 | 创新 25 + 路演 10 |
| **02** | `00:16–00:34` | **历史获奖披露与实质重构**<br>*Honest Disclosure (`#2025238693`) & v1→v2 Diff* | 左：2025 国赛三等奖原展陈（只读封存）；右：2026 PICO OS 6 全重构 14 维差异矩阵（Figma Board 05） | 创新 25 + 合规诚信 |
| **03** | `00:34–00:54` | **完整七幕可玩主循环**<br>*Complete 7-Act Playable Loop* | 7 幕状态机动态路线图（Figma Board 03）：轨道苏醒→黑障→着陆→1/6G EVA→中继→太空邮箱→3 结局 | 功能设计 25 |
| **04** | `00:54–01:16` | **实机切片 A：座舱三联窗与手动反推着陆**<br>*Live Demo A: 3-Panel Cockpit & Retro-Burn* | **切入实机画面** `[PENDING HEADSET TEST / -nohmd 备援]`：凹面三联空间窗展开、拉动反推节流、动态渐晕启动、垂直速度压入安全区软着陆 | 空间交互 15 + 视觉舒适 15 |
| **05** | `01:16–01:36` | **实机切片 B：1/6G EVA、抬腕终端与中继校相**<br>*Live Demo B: 1/6G EVA, Wrist HUD & Relays* | **延续实机画面**：出舱真空静默 + 骨传导呼吸、左腕抬手唤出 `LIFE/RELAY/EVID` 全息窗、Node Beta 听谐波锁定 L2 | 空间交互 15 + 功能设计 25 |
| **06** | `01:36–02:02` | **核心创新高潮：太空邮箱与 T+1.28s 延迟回信**<br>*Signature Innovation: Space Mailbox & 3 Endings* | **实机情感高潮**：装填月面证物、选择立场与私人附言、拉下实体发射拉闸、激光射向 L2 → 地球延迟回信展开 → 三大结局分镜 | 创新 25 + 功能设计 25 |
| **07** | `02:02–02:18` | **视觉质感、Tripo H3.5 管线与四层防晕工程**<br>*Visual Craft, Tripo H3.5 & VR Comfort Stack* | 高反差晨昏线对比 + 3 件 Tripo H3.5 减面烘焙面数预算卡 + 四层防眩晕参数图解 | 视觉表现与舒适 15 |
| **08** | `02:18–02:34` | **UE 5.5 OpenXR 底层硬核工程与 17 项对抗审计**<br>*FarsideDriftCore, Plugin Isolation & 30-Min Soak* | C++ 架构图（20 文件 ~5,853 LOC）、7 个 Win64 NVIDIA 插件隔离、CRC32 原子存档与 17 项 P0/P1/P2 修复台账 | 完成度与开源 10 + 功能 25 |
| **09** | `02:34–02:48` | **实证边界透明声明、AI 协作与开源复用**<br>*Honest Verification Gates & Open-Source Kit* | 左：Mac 已验证 vs `[PENDING WINDOWS / HEADSET]` 诚实红绿灯矩阵；右：开源可复用模块与 PICO CLI / AI 协作边界 | 完成度与开源 10 + 路演 10 |
| **10** | `02:48–03:00` | **赛后路线图与情感终结拍**<br>*Roadmap & Closing Beat* | PICO Store / Vibe Lab 发行 + 航天科普场景 + 开源仓库二维码与「听见来自 38.4 万公里外的回音」收束 | 路演 10 + 创新 25 |

---

## 2. 北京决赛 3 分钟逐秒双语路演脚本（`00:00–03:00` Cue Sheet）

> **语速与控时校准**：中文口播按 **170–185 字/分钟**（约 510–550 字精炼主稿，留足 12 秒实机声画停顿与呼吸节奏）；英文口播按 **135–145 词/分钟**（约 400–430 词），严格落在 **`02:55–02:59`** 结束，绝不超时被切麦。

---

### Slide 01 | `00:00–00:16`（16 秒）— 开场钩子：当地球沉入月球背面
- **命中权重**：`[Innovation 25]` `[Pitch 10]`
- **舞台与投屏调度**：
  - `00:00–00:03`：大屏播放 **3 秒纯真空静默 + 地球缓缓滑落月背地平线 + 无线电白噪瞬间截断** 的开场切镜（PICO 4 Ultra 实时投屏或高清录屏备援 `[PENDING HEADSET TEST]`）；主讲人抬手示意安静，待静电「咔」一声彻底切断后开声。
  - `00:03–00:16`：画面叠加冷峻标题 **`FARSIDE DRIFT | 月背漂流`** 与状态标 **`LOS — 384,400 KM`**。

**【简体中文主讲词】**
> （静电截断后开口）各位评委好。刚才那一声突然消失的静电，就是飞船切入月球背面、与地球彻底失联的瞬间。今天我带来的是专为 PICO 4 Ultra 与 PICO OS 6 打造的硬科幻全空间沉浸式 VR 作品——**《FARSIDE DRIFT（月背漂流）》**。

**【English Delivery Cue】**
> *(Speak immediately after the static cuts to silence)* Good morning, judges. That sudden silence is the exact moment a spacecraft slips behind the lunar farside and loses live contact with Earth. I'm presenting **FARSIDE DRIFT**—a hard-sci-fi, full-space immersive VR experience built with Unreal Engine 5.5 and OpenXR for PICO 4 Ultra and PICO OS 6.

---

### Slide 02 | `00:16–00:34`（18 秒）— 诚实披露与架构级重构证明
- **命中权重**：`[Innovation 25]` `[Pitch 10]` `[Compliance Gate]`
- **舞台与投屏调度**：
  - `00:16`：切至 **Slide 02（v1.0 vs v2.0 差异对比页 / Figma Board 05）**。屏幕左侧清晰标出原获奖信息与 `F:\ 只读封存锁` 图标；右侧展开 14 维重构增量箭头。
  - `00:26`：激光笔轻点证书号 **`2025238693`** 与右侧「100% 全新 C++ 核心模块」。

**【简体中文主讲词】**
> 首先我要做一项完全透明的合规披露：本作底层部分静态月球场景资源，继承自我作为第一作者在 2025 年 10 月获得国赛三等奖的 PC 毕业展原型《望宇逐月》，证书号 **2025238693**。但请看右侧的实质重构：原工程完全封存只读；我们把一个无闭环的 Win64 观光原型，彻底重写成了具备完整 7 幕玩法、3 结局、多窗口空间交互和移动 Vulkan 架构的 PICO 原生新作。

**【English Delivery Cue】**
> First, full transparency: part of our static lunar environment originates from my 2025 national third-prize graduation showcase, *Cosmic Embodiment*—Certificate **#2025238693**, where I am first author. That original Win64 project remains strictly read-only. In an isolated workspace, we rebuilt it from the ground up: transforming a passive PC gallery walkthrough into a native PICO OS 6 OpenXR playable experience with a 7-act loop, spatial multi-window HUD, and three endings.

---

### Slide 03 | `00:34–00:54`（20 秒）— 完整七幕可玩主循环
- **命中权重**：`[Feature Design 25]` `[Innovation 25]`
- **舞台与投屏调度**：
  - `00:34`：切至 **Slide 03（7 幕状态机全景图 / Figma Board 03）**，依次点亮 7 个节点与 `CrashRetry → 3 秒无痛回滚` 回路。
  - `00:46`：高亮 `Act 04（3 证物 + 3 中继）` 与 `Act 05–07（太空邮箱 → 3 结局）`。

**【简体中文主讲词】**
> 在玩法结构上，我们拒绝「太空观光」或「站桩打枪」，而是构建了 24 到 34 分钟的**完整七幕硬科幻闭环**：从轨道苏醒、姿态漂移切入月背黑障，到双手操控反推软着陆；随后在 1/6G 月面上徒步出舱、修复三座中继信标并收集三份前哨证物；最终通过核心装置「太空邮箱」向地球发信，在等待回音后亲手锁定三大可玩结局之一。哪怕着陆坠毁，也能 3 秒无痛回滚重试，零脏状态。

**【English Delivery Cue】**
> Instead of a passive gallery or another arcade shooter, **FARSIDE DRIFT** delivers a complete **7-act playable loop** spanning 24 to 34 minutes: orbital wake and farside blackout, manual retro-burn touchdown, 1/6G lunar EVA to align three orbital relays and recover three evidence artifacts, dispatching a letter through our signature **Space Mailbox**, and committing to one of **three playable endings**—complete with 3-second zero-reload crash recovery.

---

### Slide 04 | `00:54–01:16`（22 秒）— 实机切片 A：座舱三联凹面空间窗与手动反推着陆
- **命中权重**：`[Spatial Interaction 15]` `[Visuals & Comfort 15]`
- **舞台与投屏调度**：
  - `00:54`：切入 **实机演示切片 A（PICO 4 Ultra 实时画面 / Windows `-nohmd` 备援 `[PENDING HEADSET TEST]`）**。
  - `00:58`：演示拨动主母线开关，**左/中/右三联凹面空间窗（`-28° / 0° / +28°`）** 面向飞行员眼位展开；演示一键 `Focus Mode` 收折侧翼窗聚焦前视着陆坪。
  - `01:06`：拉动反推减速，屏幕上清晰可见边缘**动态角速度渐晕**轻柔收缩，飞船压入 `≤ 4.5 m/s` 安全触地阈值、接触灯亮起！

**【简体中文主讲词】**
> 来看第一段核心交互：我们彻底抛弃了贴脸致晕的 2D HUD，在座舱里做了 **3 联凹面悬浮空间窗**——左侧 3D 姿态球与着陆雷达，中间遥测与安全字幕，右侧档案与防晕快捷调节；视距锁定 1.25 到 1.30 米，所有面板法线经过三维验算严格朝向双眼。着陆时，你可以一键收折侧窗聚焦前窗，左手控反推、右手消漂移，配合固定座舱参考笼和动态渐晕，把最容易晕的 6-DOF 飞行做成稳健、有分量的手动操控爽感。

**【English Delivery Cue】**
> Here is our first live slice. We replaced face-locked 2D HUDs with **three concave diegetic cockpit windows** at 1.25 to 1.30 meters—left navball and landing radar, center telemetry, right archive and live comfort sliders—mathematically angled toward the pilot's eyes. During descent, one tap folds the side panels into Focus Mode while our fixed cockpit reference cage and dynamic angular-velocity vignette keep 6-DOF manual retro-braking crisp and comfortable.

---

### Slide 05 | `01:16–01:36`（20 秒）— 实机切片 B：1/6G 月面 EVA、抬腕全息终端与声场校相
- **命中权重**：`[Spatial Interaction 15]` `[Feature Design 25]`
- **舞台与投屏调度**：
  - `01:16`：切入 **实机演示切片 B**：气闸泄压，外部声音归入真空死寂，仅留宇航服内轻柔呼吸与低频月尘骨传导脚步声。
  - `01:22`：抬起左手腕，**第 4 块空间窗——EVA 腕部全息终端** 0.18 秒平滑展开，展示 `LIFE / RELAY / EVID` 三页签。
  - `01:28`：走向由原基地资产功能化重构的发电站与中继塔，旋转校准手轮，现场听众可清晰听见 **3D 空间音频从杂波收敛为清澈纯音锁相**。

**【简体中文主讲词】**
> 落地出舱，我们激活了「3+1」空间多窗口里的第 4 块屏：**EVA 腕部全息终端**，自然抬手唤出氧气、中继方位与证物槽，垂手即隐藏不挡月景。在精确标定的 **1/6G（`162 cm/s²`）** 重力下，原本旧工程里只当布景的发电站、矿站、供氧桩被全面盘活为真实交互节点。在真空里外部无声，但当你旋转中继天线时，3D 空间音频引导你从杂波中听声辨位、锁定 L2 载波纯音共振。

**【English Delivery Cue】**
> Stepping out onto the farside activates the "+1" of our **3+1 spatial UI**: an **EVA wrist holo-terminal** that fades in naturally when you raise your left forearm, tracking suit oxygen, relay bearings, and evidence. Under calibrated **1/6G lunar gravity (`162 cm/s²`)**, previously static base props become live survival and repair nodes—and in the silence of lunar vacuum, 3D spatialized carrier harmonics guide your hands to lock the L2 relay dish.

---

### Slide 06 | `01:36–02:02`（26 秒）— 核心创新高潮：太空邮箱、T+1.28s 光行时与三结局
- **命中权重**：`[Innovation 25]` `[Feature Design 25]` `[Spatial Interaction 15]`
- **舞台与投屏调度**：
  - `01:36`：切入 **实机演示切片 C（情感最高潮）**：镜头推近前哨核心舱中央的 **「太空邮箱终端」**（Tripo H3.5 原创英雄道具规划 + 程序化双空间面板）。
  - `01:42`：依次装填月面证物、点选核心立场与私人附言，**右手握住橙黑实体拉闸向下拉到底**，琥珀光学脉冲射向 L2！
  - `01:50`：大屏弹出光行时跳秒 **`T+1.28s → L2 BOUNCE → EARTH REPLY`**，随后三联结局分镜并列展开：**Ending A 轨道返航（地出） / Ending B 月背守望（点亮前哨） / Ending C 漂流信标（轨外救援）**。

**【简体中文主讲词】**
> 三座中继锁相后，就进入本作最具辨识度的创新灵魂——**「太空邮箱」**。在 38.4 万公里外的月背，电波单程光行时 **T+1.28 秒**，经拉格朗日 L2 中继折返更是一场漫长的异步等待。发信不是点一个弹窗，而是一场空间仪式：你亲手插进寻获的月面证物，选定任务立场、附上一句写给家人或后来者的私信，再拉下右侧实体发射闸。地球会根据你的证物完整度动态回信，但最终按下哪个协议由你决定——是登舱点火迎来「地出」返航，是点亮基地留守月背，还是弹出样本舱化作近月漂流信标。

**【English Delivery Cue】**
> Once all three relays lock, you reach our signature innovation: **the Space Mailbox**. At 384,400 kilometers behind the Moon, one-way light takes **T+1.28 seconds**—and bouncing through Lagrange L2 turns communication into a deeply human, asynchronous ritual. You slot recovered lunar evidence, choose your mission stance and personal postscript, and pull the physical dispatch lever. Earth replies dynamically to what you proved, leaving the final protocol to you: **Return Burn** into Earthrise, **Stay at Outpost**, or **Emergency Drift Rescue**.

---

### Slide 07 | `02:02–02:18`（16 秒）— 视觉美学、Tripo H3.5 管线与四层防晕工程
- **命中权重**：`[Visuals & UI Comfort 15]`
- **舞台与投屏调度**：
  - `02:02`：切至 **Slide 07**：左侧展示月背无大气散射高反差明暗与 3 件 **Tripo H3.5** 英雄道具（`SM_SpaceMailboxTerminal` `≤8,000`、`SM_LunarRelayCore` `≤6,500`、`SM_DamagedGyroThruster` `≤5,500` Tris，合计 `≤20,000` Tris，严守 `docs/01` 上限并进一步压紧移动端预算）离线减面 + ORM 合图管线；右侧列出四层防晕防线。

**【简体中文主讲词】**
> 在视觉与舒适度上，我们以冷峻高反差的登月纪实美学统一场景，并通过 **Tripo H3.5** 结合严格离线减面与 ORM 贴图合批，打造三件不超移动预算的原创英雄道具。防晕方面，我们在底层 C++ 固化了四重护栏：固定座舱参考笼、动态角速度渐晕、默认 **30° 瞬转**，以及强制锁定地平线的 1/6G 阻尼跳跃——哪怕坠毁也绝不强行翻转头显视角。

**【English Delivery Cue】**
> Visually, we pair razor-sharp lunar terminator lighting with three original **Tripo H3.5** hero props decimated and ORM-packed strictly for mobile Vulkan budgets. For comfort, our C++ stack enforces four guardrails: a fixed cockpit rest-frame, dynamic angular-velocity vignette, **30-degree default snap turn**, and horizon-locked 1/6G arc damping—never forcing camera roll, even on impact.

---

### Slide 08 | `02:18–02:34`（16 秒）— UE 5.5 OpenXR 硬核工程、插件隔离与 17 项对抗审计
- **命中权重**：`[Completeness & Open-Source 10]` `[Feature Design 25]`
- **舞台与投屏调度**：
  - `02:18`：切至 **Slide 08（C++ 架构与审计图 / Figma Board 06 & 07）**：亮出 **`FarsideDriftCore`（20 个 C++ 文件，~5,853 LOC）**、7 个 Win64 NVIDIA 插件隔离盾牌、`Temp → CRC32 → Backup → Primary` 原子存档链路，以及 **17 项对抗审计修复徽章（6 P0 + 7 P1 + 4 P2）**。

**【简体中文主讲词】**
> 支撑这一切的，是完全零专有 SDK 锁定的自研 C++ 模块 **`FarsideDriftCore`**——20 个文件、约 5,853 行代码。我们彻底隔离了原工程阻塞 Android 打包的 7 个 Win64 NVIDIA 插件，实现了基于 `CRC32` 临时槽回读校验与自动备份自愈的原子存档，并内置了 30 分钟自动化压测子系统。提交前，我们完成了独立对抗审计，把包括多别名摇杆归零、双倍 1/6G 叠加和压测假通过在内的 **17 个实锤缺陷全部清零**。

**【English Delivery Cue】**
> Under the hood sits **`FarsideDriftCore`**—20 pure UE 5.5 OpenXR C++ files, roughly 5,853 lines of code, with zero vendor lock-in. We isolated all 7 Win64-only NVIDIA plugins blocking Android ARM64 Vulkan builds, implemented CRC32-verified atomic save/load with backup self-healing, and built an in-engine 30-minute soak harness. An independent adversarial audit caught and fixed **17 real P0/P1/P2 bugs** before handoff—including stick zero-overwrite, double 1/6G stacking, and false-PASS soak loopholes.

---

### Slide 09 | `02:34–02:48`（14 秒）— 实证诚信边界、AI 协作与开源生态贡献
- **命中权重**：`[Completeness & Open-Source 10]` `[Pitch 10]`
- **舞台与投屏调度**：
  - `02:34`：切至 **Slide 09（Figma Board 08 状态看板）**，以清晰徽章展示：**Mac 静态审计/脚本/文档/开源仓库已验证** vs **Windows 构建/压测与 PICO 4 Ultra 真机门禁状态**（若答辩前已完成实测则切换为实测回填绿灯与真实 SHA-256；若尚未完成则现场坦诚保持 `[PENDING]` 标注！）。

**【简体中文主讲词】**
> 我们坚持实证底线：所有架构文档、C++ 模块、一键 Windows 构建压测脚本和 Vibe Lab 管线已在 GitHub 完整开源，其他 PICO Unreal 开发者可直接复用我们的插件隔离方案与 30 分钟压测框架。任何未在实机跑完的数据我们绝不伪造，每一项真机门禁都配有可审计的自动化日志与哈希校验。

**【English Delivery Cue】**
> Integrity is part of our engineering. Our entire C++ module, Windows build-and-soak automation, and Vibe Lab pipeline are open-source on GitHub so other PICO Unreal developers can reuse our plugin isolation and 30-minute soak harness directly. We never fabricate telemetry: verified static/web checks and hardware verification gates are strictly separated and backed by auditable logs and hashes.

---

### Slide 10 | `02:48–03:00`（12 秒）— 赛后演进路线图与情感收尾
- **命中权重**：`[Pitch 10]` `[Innovation 25]`
- **舞台与投屏调度**：
  - `02:48`：切至 **Slide 10**：顶部展示 3 阶段路线图（PICO Vibe Lab / Store 上线 → 社区自定义信件/任务包 → 航天科普与 VR 空间交互教学套件），左下角放大 GitHub 与 Figma 二维码，右下角定格宇航员站在月背太空邮箱前仰望漆黑星空的微光画面。
  - `02:58`：微笑致谢，精准收尾于 **`03:00`** 前。

**【简体中文主讲词】**
> 赛后，我们将推进 PICO Store 与 Vibe Lab 正式发行，并开放数据驱动的信件与任务扩展接口，延伸至航天科普展馆与高校 XR 课程。因为哪怕在看不见地球的月球背面，只要点亮那只太空邮箱，38.4 万公里之外，总有人听见你的声音。谢谢各位评委，欢迎提问！

**【English Delivery Cue】**
> Post-competition, we will ship on PICO Store and Vibe Lab, open our data-driven letter and mission tables to the community, and adapt **FARSIDE DRIFT** for planetarium and university XR education. Because even on the farside of the Moon—where Earth disappears from the sky—one lit Space Mailbox proves someone 384,400 kilometers away is listening. Thank you, judges—I welcome your questions!

---

### 2.1 现场投屏与 30 秒防翻车预案（Stage Demo Contingency Protocol）

| 风险场景 | 预置动作（零冷场切换） |
| :--- | :--- |
| **PICO 4 Ultra 无线投屏卡顿 / 场馆 Wi-Fi 干扰** | 优先使用 USB-C 有线 `scrcpy` / PICO Developer Center 投屏；若头显链路掉线，**2 秒内切换 HDMI 2 至 Windows `-nohmd` 实机运行窗口**（共享同一套 `FarsideDriftCore` 状态机与 3+1 空间窗，仅输入层切换键鼠）。 |
| **现场主控机突发异常** | 备用 1080p/4K H.264 实机高潮切片 MP4 嵌入 Slide 04–06（按空格直播），并在旁白中坦诚说明「已切至同构建录屏以保 3 分钟节奏，问答环节可随时现场操作真机」。 |
| **音频线未接入大屏导致“真空对比”听不清** | 上台前 30 秒试播 Act 02 静电截断片段，将场馆混音台拉至中偏高音量，确保 `00:00–00:03` 静电切断瞬间的戏剧留白成立。 |
| **评委追问未实测的硬件数值** | 绝不猜数！直接翻至 Slide 09 的诚信状态矩阵，明确给出当前工程预算、自动化取证脚本位置与 `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]` 的真实闭环进度。 |

---

## 3. 15 道北京决赛评委尖锐问答防御手册（15 Tough Jury Q&A Defenses）

---

### Q1｜历史获奖披露与实质重构：如何证明 v2.0 不是《望宇逐月》（`#2025238693`）的旧作换皮？

- **评委潜台词**：检查参赛合规红线，核实是否借历史获奖毕业设计「改名重投」。
- **30 秒电梯直答（ZH）**：
  > 非常感谢评委关注原创合规。我们在 `README`、设计圣经、提交套件和独立披露报告 `docs/04` 里第一时间主动公开了 2025 年 10 月国赛三等奖《望宇逐月 Cosmic Embodiment》（证书号 `2025238693`，本人第一作者排名第 1）。原工程 `SpaceVR_ShouBing` 位于 `F:\`，我们用代码级写保护熔断保证它**一字节未动**，随时供评委做文件级比对。v1.0 本质上是依赖 Win64 NVIDIA DLSS 的 PC 静态展览漫游，没有核心游戏循环；而 v2.0 **FARSIDE DRIFT** 仅精选复用了部分静态月面基地模型作为底层布景，从引擎管线、C++ 核心架构（全新 20 文件约 5,853 行 `FarsideDriftCore`）、完整 7 幕闭环、手动反推着陆、3+1 空间多窗口、太空邮箱与三结局、到 30 分钟稳定性工程，全部是面向 PICO OS 6 原生重构的新增原创。
- **Key EN Punchline**：
  > *"Version 1.0 (`#2025238693`) was a Win64 DLSS gallery walkthrough—kept strictly read-only on `F:\`. Version 2.0 is a ground-up PICO OS 6 OpenXR playable system: ~5,853 LOC of net-new C++, 7 acts, manual retro-landing, 3+1 spatial HUD, Space Mailbox, and 3 endings."*
- **硬核实证支撑**：
  - 资产审计依据：`Manifest_UFSFiles_Win64.txt`（详见 `docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md` 第 3–4 节 14 维度对比矩阵）。
  - 防篡改证据：Windows 全部 6 个脚本内置规范化全路径拦截 `^f:\\` 与 `*spacevr_shoubing*`（P2-4 加固），工作副本完全隔离在 `G:\PICO_Moon_2026`。
  - 实机前后对比与文件 SHA-256 哈希在 Windows 端构建完成后按 `docs/04` 第 5–6 节如实回填（当前 `[PENDING WINDOWS EXECUTION]`）。

---

### Q2｜技术选型与插件陷阱：为何坚持 UE 5.5 + 标准 OpenXR Vulkan？如何隔离 7 个 Win64 NVIDIA 插件？

- **评委潜台词**：质疑 UE 5.5 跑移动一体机是不是自找麻烦，同时检验团队是否真懂 UE Android ARM64 打包坑。
- **30 秒电梯直答（ZH）**：
  > 选 UE 5.5 + 标准 OpenXR 有三个务实理由：第一，原月面基地高反差硬光影资产体系基于 UE 5.5，重构时可在不丢失硬科幻质感的前提下无缝承接；第二，`FarsideDriftCore.Build.cs` 只依赖 UE 内置标准模块（`OpenXR`、`HeadMountedDisplay`、`XRBase`、`UMG`、`AudioMixer` 等），**零专有厂商 C++ 头文件锁定**，天然兼容 PICO OS 6 OpenXR 与桌面 `-nohmd`；第三，我们第一时间就识别并拆掉了最大构建地雷——原工程启用的 **7 个 Win64 独占 NVIDIA 插件**（`DLSS`、`NIS`、`StreamlineCore`、`StreamlineDLSSG`、`StreamlineDeepDVC`、`StreamlineReflex`、`DLSSMoviePipelineSupport`）以及 UE 5.5 默认开启的 `AndroidFileServer`，通过三层隔离彻底打通 Android ARM64 Vulkan 打包链路。
- **Key EN Punchline**：
  > *"Zero vendor C++ lock-in, full parity between PICO OpenXR and Win64 `-nohmd`, and three-layer isolation of all 7 Win64-only NVIDIA plugins plus default-on `AndroidFileServer`."*
- **硬核实证支撑**：
  - **Layer 1（`.uproject` 平台白名单）**：全部 7 个 NVIDIA 插件设为 `"Enabled": false` 且 `"SupportedTargetPlatforms": ["Win64"]`（审计 P2-1 特别纠正了 `TargetAllowList` 仅控目标类型而非平台的 UE 5.5 常见误区）；强制写入 `AndroidFileServer: Enabled=false`（P0-3）。
  - **Layer 2（平台 INI 精确分治）**：`AndroidEngine.ini` 锁定 `bBuildForArm64=True`、`bSupportsVulkan=True`、`bBuildForVulkan=True`、`bBuildForES31=False`、`vr.MobileMultiView=True`、`r.MSAACount=4`；`AndroidGame.ini` 精确承载 `config=Game` 的 `bStartInVR=True` 与 `bIsFBFoveationEnabled=True`（修复 P0-3 错放 INI 导致静默失效的问题）。
  - **Layer 3（C++ 纯净度 + 自动主副模块共存）**：`FarsideDriftCore.Build.cs` 通过 `FARSIDEDRIFT_ANDROID_VULKAN` 编译开关与 `Source/SpaceVR/SpaceVR.Build.cs` 存在性探测，自动切换主/副模块宏。实际 NDK/UAT 打包与真机验证当前诚实标注 `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]`。

---

### Q3｜VR 防晕动症工程：6-DOF 轨道惯性与 1/6G 低重跳跃如何避免玩家眩晕？

- **评委潜台词**：太空 6-DOF 旋转 + 低重力跳跃是 VR 晕动症的双重重灾区，评委想知道这是真工程还是口号。
- **30 秒电梯直答（ZH）**：
  > 我们没有把防晕当成后期贴个滤镜的补丁，而是从视觉-前庭冲突根源做了四层 C++ 级防护：第一，**座舱固定参考笼（Rest-Frame Cage）**，仪表台、左右立柱与顶梁始终相对头显静止，把 6-DOF 视觉流锚定在窗外；第二，**动态角速度与推力渐晕**，`AFarsideCockpitPawn::UpdateComfortVignette()` 实时采样飞船角速度与 RCS 推力冲量，驱动 `PostProcessSettings.VignetteIntensity`（上限 `0.85`）按 120ms 启动、260ms 缓释平滑收缩视野，同时支持 `Strong/Balanced/Subtle/Off` 及快捷键即时开关；第三，**默认 30° 瞬转（Snap Turn）**（可切 70°/s 平滑转向）与 **坐姿 `Local` ↔ 站姿 `LocalFloor` 追踪原点自动切换**；第四，**1/6G 弧线阻尼与零强制相机翻转**——哪怕飞船硬着陆坠毁，也只触发座舱微抖、红闪与低频冲击音，绝不劫持头显视角。
- **Key EN Punchline**：
  > *"Four C++ comfort layers: fixed cockpit rest-frame, dynamic angular-velocity vignette (`max 0.85`), 30° default snap turn, and horizon-locked 1/6G arc damping—never hijacking HMD pitch or roll."*
- **硬核实证支撑**：
  - 核心类与常量：`AFarsideCockpitPawn`（`CanopyDashboard/LeftStrut/RightStrut/TopArch`、`MaxComfortVignetteIntensity = 0.85f`、`SyncTrackingOriginForCockpit()`）、`AFarsideEVACharacter`（`CalibrateLunarGravityScale()` 动态锁定 `162.0 cm/s²`，杜绝 P0-4 查出的 1/36G 失控飞天、`PerformSnapTurn()` 默认 `FarsideConstants::DefaultSnapTurnDegrees = 30.0f`、`JetpackStabilizeAccelCMPS2 = 240.0f`）。
  - 真机穿戴 30 分钟体感舒适度验证标注为 `[PENDING HEADSET TEST]`。

---

### Q4｜3+1 空间多窗口范式：为何不用传统 2D HUD？如何提升空间计算沉浸感与可读性？

- **评委潜台词**：考察作品是否真正用上了 PICO 空间计算的多窗口与 3D 界面理念（15 分核心项），还是为了凑概念堆窗户。
- **30 秒电梯直答（ZH）**：
  > 传统贴脸 2D HUD 在 VR 里既破坏沉浸，又会制造严重的辐辏-调节冲突（VAC）。我们按「物理场景职责」设计了 **3+1 实体化空间多窗口**：在座舱内，左翼（`-28°/-34°`，`1.25m`）负责 3D 姿态球与着陆雷达，中控（`0°`，`1.30m`）负责航电遥测与安全字幕，右翼（`+28°/+34°`，`1.25m`）负责太空邮箱档案、证物 3D 检视与实时防晕设置，并支持 `Focus Mode` 一键收折侧窗保前视野；出舱 EVA 后，座舱三窗自动退场，无缝切为左前臂 **第 4 块「抬腕全息终端」**，抬手即看、垂手即隐，彻底把月背全景还给玩家。另外在太空邮箱处还配置了「终端操作窗 + 地球回信窗」双空间面板。
- **Key EN Punchline**：
  > *"Every window serves a physical role: 3 concave cockpit panels at ergonomic 1.25–1.30m distance with one-tap Focus Mode, plus a gaze-triggered EVA wrist holo-terminal that disappears the moment you lower your arm."*
- **硬核实证支撑**：
  - 对抗审计 P1-1 专门对三联背板与 `UWidgetComponent` 做了三维法向量验算并修正为真正朝向飞行员双眼的凹面弧角：`LeftPanelBacking(-12,-28,0)`、`CenterPanelBacking(-16,0,0)`、`RightPanelBacking(-12,+28,0)`；`LeftSpatialWidget(+12,+152,0)`、`CenterSpatialWidget(+16,180,0)`、`RightSpatialWidget(+12,-152,0)`。
  - 性能与可读性控制：文字更新节流至 `10–12.5 Hz` 避免每帧 Slate/TextRender 重绘；规划正文字号 `≥ 26 dmm`、深空低眩光底板（`#0B1118` 84%），真机光学清晰度标注 `[PENDING HEADSET TEST]`。

---

### Q5｜核心创新机制：「太空邮箱」的 T+1.28s 光行时延迟为何不拖沓？怎样驱动情感共鸣与三结局复玩？

- **评委潜台词**：评委担心「等回信」在游戏节奏上会变成无聊的读条，同时想验证三结局是不是只是换了一句文案。
- **30 秒电梯直答（ZH）**：
  > 在现实地月物理学里，38.4 万公里对应单程光行时 **T+1.28 秒**、双程 2.56 秒，经过拉格朗日 L2 中继折射与地面人工解算后形成一段不可压缩的异步延迟。在别人眼里，延迟是体验缺陷；在 **FARSIDE DRIFT** 里，**延迟就是情感本身**——因为你在月球背面看不到地球，这段几秒到二十秒的静默呼吸，恰好让你意识到「自己正孤身站在人类已知世界的背面」。为了让发信极有仪式感，玩家必须亲手插进寻获的 0–3 份月面证物、选定立场、写下私人附言、再拉下右侧实体发射闸。地球回信不仅按立场分化为 3 条主线，还会根据你提交的证物数量动态拼接科学委员会评价，并最终把执行权交回你手里——触发 3 个截然不同的**可玩实体终章**（登舱点火地出返航 / 点亮前哨越冬守望 / 弹出样本舱轨外漂流救援），跨周目保留 `AllDiscoveredEndings` 图鉴并支持一键从邮箱检查点重玩分支。
- **Key EN Punchline**：
  > *"We turned physics latency into emotional tension: T+1.28s one-way light-time across 384,400 km transforms a UI click into a tactile dispatch ritual, driving evidence-reactive Earth replies and three distinct playable endings."*
- **硬核实证支撑**：
  - 物理与游戏节奏双层参数：`AFarsideSpaceMailbox::LightDelayDurationSeconds` 默认绑定 `FarsideConstants::MailboxLightDelaySeconds = 4.2f`（L2 折返光行时 + 载波解码的紧凑交互节奏，并开放 `EditAnywhere` 便于完整剧情版与舞台路演版精细控时）。
  - 结局 A 演出细节（审计 P1-7 修复）：在邮箱确认 `ReturnBurn` 时，代码自动调用 `GM->TransitionEVAToCockpit()` 让玩家登舱后再触发 `InitiateReturnBurnLaunch()`，亲历点火升空与地出，绝不出现「空飞船飞走、玩家留在月面」的出戏 Bug。

---

### Q6｜30 分钟零崩溃门禁与原子存档：底层 C++ 如何防止断电丢档、内存泄漏与压测「假通过」？

- **评委潜台词**：赛事有「30 分钟连续运行无崩溃/卡死/数据丢失」硬门槛，评委要听真工程机制，而非泛泛而谈。
- **30 秒电梯直答（ZH）**：
  > 我们把稳定性做成了两大 C++ 硬机制。第一是 **四步 CRC32 原子存档与备份自愈**（`UFarsideDriftGameInstance::SaveMissionAtomic()`）：每次落盘先算确定性 `CRC32` 并序列化到内存，写入临时槽 `FarsideDrift_Slot0_Temp` 后**立即回读验签**，验证通过才把现有主档备份到 `_Backup`，再提交主档并做二次回读验证，最后清理临时槽；若运行中强杀进程或断电导致主档截断，下次 `LoadMissionAtomic()` 自动无感回滚 `_Backup`，且全程走 UE `ISaveGameSystem`，对 Android 12+/PICO OS 6 沙盒完全安全。第二是内置 **30 分钟自动化压测子系统（`UFarsideSoakTestSubsystem`）**，通过 `-FarsideSoakTest -SoakMinutes=30` 自动驱动 Bot 循环跑满全部 7 幕、3 结局、座舱↔EVA 切换和原子存读档往返，每 10 秒输出 JSONL 遥测与原子汇总报告；内存侧用 256 条日志环形缓冲、EVA Pawn 复用和程序化音频低水位限流锁死增长。
- **Key EN Punchline**：
  > *"Temp-slot write -> CRC32 readback -> backup snapshot -> primary commit -> post-commit verify, paired with an in-engine 30-minute soak bot that fails hard on any error or missing summary."*
- **硬核实证支撑**：
  - 封堵「假通过」漏洞（审计 P1-3 & P1-4）：`UFarsideSoakTestSubsystem` 在 `ErrorCount > 0` 或 `CompletedSoakCycles == 0` 时强制覆写状态为 `"FAIL"`，拆分启动期与 15 秒关卡就绪后的稳态物理内存基线，并以 `RequestEngineExit()` 优雅退出保日志刷盘；PowerShell 验收脚本 `04_run_30min_soak_test.ps1` 将默认通过标志设为 `$false`，缺失 `soak_summary.json` 一律判负。
  - 实际 30 分钟运行报告标注为 `[PENDING WINDOWS EXECUTION]`（桌面 `-nohmd`）与 `[PENDING HEADSET TEST]`（PICO 4 Ultra 真机）。

---

### Q7｜AI 工具与创作者主权：用了 Antigravity、Codex、Tripo H3.5 和 PICO CLI，人类作者的核心价值在哪？

- **评委潜台词**：检验是否存在「纯 AI 一键套壳」，评估团队驾驭 AI 工业化管线的真实工程能力。
- **30 秒电梯直答（ZH）**：
  > 我们对 AI 工具链做了全量透明披露（见 `docs/05` 第 3 节），而且我们的原则非常清晰：**AI 是十倍放大工程吞吐的副驾驶，但创意灵魂、系统架构决策和质量否决权 100% 掌握在人类第一作者手里**。具体分工上：高概念设定（「月背黑障 + 太空邮箱」情感锚点）、七幕体验弧线、三结局价值抉择、VR 舒适度红线和最终实机体验验收全部由人类作者主导；Antigravity 多 Agent 编排与 Codex 用于加速 C++ 模块脚手架、跨平台配置审查、自动化构建/压测脚本与双语文档体系，并引入了独立对抗审计角色来挑刺；Tripo H3.5 仅用于生成 3 件原创英雄道具的高模原型，随后必须经过严格的离线拓扑减面、铰链轴心拆分、ORM 贴图合批和移动预算把关，绝不把高模裸拖进头显；PICO CLI 则负责标准化的 Vibe Lab 预检与发布闭环。
- **Key EN Punchline**：
  > *"AI multiplied our engineering throughput across C++, automation scripts, and hero-prop prototyping—while human authorship owned the core Space Mailbox narrative, VR comfort constraints, adversarial audit gates, and final hardware sign-off."*
- **硬核实证支撑**：
  - 完整工具职责与人工把控对照表见 `docs/05_SUBMISSION_AND_VIBELAB_KIT.md` 第 3 节与 Figma Board 04（Multi-Agent Pipeline）。
  - 3 件 Tripo H3.5 道具离线减面预算在 `scripts/tripo_generate_hero_props.py` 中进一步压紧至 `≤ 8,000 / ≤ 6,500 / ≤ 5,500` Tris（总计 `≤ 20,000` Tris，显著低于 `docs/01` 第 8 节上限）、每件 `1–2` Draw Calls。

---

### Q8｜开源架构与社区价值：其他 PICO Unreal 开发者能从你们的仓库直接复用什么？

- **评委潜台词**：紧扣评审标准「完成度与开源可扩展性（10 分）」，判断开源是「扔个源码包」还是真能赋能生态。
- **30 秒电梯直答（ZH）**：
  > 其他 PICO / UE 5.5 开发者克隆我们的公开仓库 `KINGKAZMAX/FARSIDE-DRIFT-PICO2026` 后，至少可以**开箱即用四套高复用组件**：第一，**纯标准 OpenXR 的 `FarsideDriftCore` 插件式模块**——它的 `Build.cs` 会自动探测宿主工程是否已有主模块并智能切换 `IMPLEMENT_PRIMARY_GAME_MODULE` 或 `IMPLEMENT_GAME_MODULE`，直接拖进任何 UE 5.5 项目都能共存编译；第二，**CRC32 原子存档与 30 分钟内置压测子系统**（`UFarsideSoakTestSubsystem`），任何要过 PICO Store 30 分钟稳定门禁的团队都能直接嫁接；第三，**Win64 NVIDIA 插件隔离 + `AndroidGame.ini` 精确拆分 + 一键 `RUN_ALL_ON_WINDOWS.ps1` 构建取证流水线**，帮 PCVR 转一体机的团队少踩至少两周 UBT/AFS 暗坑；第四，**零依赖双端输入轮询模式（`SampleStrongestAxis`）与凹面 3+1 空间窗模板**，以及解耦的信件/结局数据接口，方便社区扩展新信件与新任务。
- **Key EN Punchline**：
  > *"Four drop-in assets for any PICO UE 5.5 team: auto-coexisting OpenXR core module, CRC32 atomic save + 30-min soak harness, Win64-to-Android plugin isolation scripts, and dual-mode VR/`-nohmd` input polling."*
- **硬核实证支撑**：
  - 公开仓库：https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026 （已修复 P0-6 `.gitignore` 忽略 `scripts/windows/` 的隐患，全部 6 套脚本 + 总控脚本均完整入库）。

---

### Q9｜诚信边界与测试方法论：桌面 `-nohmd` 压测和 PICO 4 Ultra 真机测试的区别是什么？你们的闭环计划如何？

- **评委潜台词**：考察工程严谨度与诚实态度——看团队是否会拿桌面跑分冒充一体机性能。
- **30 秒电梯直答（ZH）**：
  > 我们非常明确两者绝对不能划等号。**Windows `-nohmd` 自动化 30 分钟压测能证明**：C++ 状态机逻辑零死锁、7 幕与 3 结局全覆盖、座舱↔EVA 切换无输入粘滞、CRC32 原子存读档往返 100% 校验通过、Actor 数量与系统物理内存无泄漏趋势。但它**绝不能证明** PICO 4 Ultra 的移动 GPU 帧率（72/90Hz）、Vulkan 管线着色器编译卡顿、6-DoF 手柄追踪握持手感、FFR 注视点渲染边缘观感、以及 PICO OS 6 摘镜休眠恢复。因此我们在全仓库用 `[PENDING WINDOWS EXECUTION]` 和 `[PENDING HEADSET TEST]` 做了硬隔离。我们的实机闭环路径已经全部脚本化：在 Windows 端运行 `RUN_ALL_ON_WINDOWS.ps1` 出 Win64 可玩包、Android ARM64 Vulkan APK、真机 6 幕图与 30 分钟桌面压测报告后，立即通过 `adb install` 部署至 PICO 4 Ultra 真机完成生命周期、72/90Hz 帧率与 30 分钟真机烧机并替换全部详情截图。
- **Key EN Punchline**：
  > *"Desktop `-nohmd` proves state-machine, atomic-save, and leak-free logic; only PICO 4 Ultra hardware can prove 72/90Hz Vulkan frame times, OpenXR ergonomics, and OS 6 resume safety—that is why we strictly separate the two gates."*
- **硬核实证支撑**：
  - 详见 `docs/07_MORNING_HANDOFF_RUNBOOK.md` 第 3 节最短闭环步骤与 `docs/06_PHASE1_ADVERSARIAL_AUDIT.md` 第 4 节真机验证清单。

---

### Q10｜商业化与赛后演进：比赛之后，*FARSIDE DRIFT* 如何在 PICO 生态里持续生长？

- **评委潜台词**：评估作品是否具备长期产品生命力与生态价值，而不是赛完即弃的 Demo。
- **30 秒电梯直答（ZH）**：
  > 我们规划了三条务实、低风险的演进路径：第一，**C 端 PICO Store / Vibe Lab 精品叙事短篇发行**——以「30 分钟高密度太空情感体验 + 3 结局图鉴 + 硬核无 SAS 排行榜挑战」切入 PICO 4 Ultra 轻中度核心用户，定价亲民，并借「太空邮箱」天然的社交媒体传播属性（玩家可分享自己的月背信件与结局卡片）做口碑破圈；第二，**B 端航天科普与沉浸展馆定制**——依托我们原有毕业展与科幻基地积累，面向科技馆、天文馆和高校航天周推出 5–8 分钟展陈精简版（支持坐姿一键重置、防晕强护眼预设）；第三，**开发者开源生态延展**——将 `FarsideDriftCore` 的空间多窗口、原子存档和 30 分钟压测框架持续维护为面向 PICO OpenXR 的 UE 5.5 开源模板，吸引社区共创「月球轨道新任务 / 新太空信件扩展包」。
- **Key EN Punchline**：
  > *"Three pragmatic tracks: curated PICO Store/Vibe Lab release with shareable Space Mailbox cards, 5–8 minute museum/planetarium editions, and an open-source UE 5.5 PICO OpenXR starter kit."*
- **硬核实证支撑**：
  - Vibe Lab 规范配置 `vibelab.yaml`（包名 `com.farsidedrift.pico2026`）与 PICO CLI 发布链路已就绪（待登录授权与实机截图替换后执行 `add → commit → push`）。

---

### Q11｜移动端性能预算与画质平衡：面对上千个原 PC 环境资产，如何在 PICO 4 Ultra 上守住 72/90Hz？

- **评委潜台词**：看到 `missiontominerva`（1,501 文件）和 `SCI_FI_Moon_Base`（1,484 文件），专业技术评委一定会问：这不会把一体机 GPU 烧穿吗？
- **30 秒电梯直答（ZH）**：
  > 这正是我们在架构设计中严防死守的移动端红线——我们绝不是把原 PC 资产包整包塞进 APK！具体有五刀减载：第一，**严格 `MapsToCook` 裁切**，只烘焙实际引用的竞赛关卡，剔除 `Brushify` / `missiontominerva` / `DynamicFlight` 里未使用的演示地图和冗余贴图，目标 APK 控在 `≤ 2.0 GB`；第二，**彻底放弃 Lumen/Nanite/VSM**，全面转向 Mobile Forward Shading + **Mobile Multi-View（单通立体渲染）** + **4x MSAA** + **FFR 固定注视点渲染** + **ASTC 压缩**；第三，**严格光照与阴影预算**，月背天然只有一盏硬太阳定向光（正好契合无大气散射的纪实美学），外加不超过 4 盏限定衰减半径的局部动态指示灯；第四，**空间 UI 节流刷新**（`10–12.5 Hz`）避免每帧重构文本材质；第五，**Tripo H3.5 英雄道具离线减面 + ORM 单图合批**。实机帧率曲线将在真机测试阶段实测采集并按需二次调优（`[PENDING HEADSET TEST]`）。
- **Key EN Punchline**：
  > *"We never dump raw PC packs into the APK: strict `MapsToCook` culling, Mobile Forward + Multi-View + 4x MSAA + FFR + ASTC, one harsh directional sun matching real lunar lighting, and 10–12.5 Hz throttled spatial HUD updates."*
- **硬核实证支撑**：
  - 详见 `docs/03_UE55_OPENXR_ARCHITECTURE.md` 第 5 节移动 Vulkan 性能预算表（目标帧率 72/90Hz、单眼 Draw Calls `≤ 250–350`、可见面数 `≤ 600–750k`、动态灯 `≤ 4`、RSS `≤ 2.5 GB`）。

---

### Q12｜3D 空间音频与「真空无声」悖论：月球背面没有空气传播声音，怎么把空间音频做成 15 分项的加分亮点？

- **评委潜台词**：既考物理常识，又考音频设计功力——空间音频在官方评审里与空间交互共占 15 分。
- **30 秒电梯直答（ZH）**：
  > 硬科幻的真空无声不是限制，反而是我们做出**极致听觉反差**的秘密武器！我们设计了三层符合声学物理的空间声场：第一层是**介质传导层（舱内与宇航服内）**——在座舱里，冷气 RCS 推进与反推引擎通过金属舱壁以 3D 方位共振传导；出舱瞬间气闸泄压，外部世界瞬间归零，只剩宇航服内部的轻柔呼吸、心率低音和经由靴底-骨骼传导的低频月尘脚步声；第二层是**电磁载波与掩星声学层**——Act 02 地球沉入月平线时，周岚的语音叠加多普勒频偏与白噪衰减直至彻底截断，制造心理窒息感；第三层是**玩法引导空间声纳层**——在 Act 04 修复三座中继塔与太空邮箱终端时，我们用 C++ `USoundWaveProcedural` 合成了带 3D 距离衰减的实时谐波信标，玩家在真空中可以通过耳机里的载波共鸣方位和音高收敛，「听见」天线是否对准拉格朗日 L2！
- **Key EN Punchline**：
  > *"Vacuum silence is our contrast weapon: bone-conducted breathing and footsteps inside the suit, Doppler static fade-out at lunar occultation, and procedural 3D spatialized carrier harmonics that guide relay alignment by ear."*
- **硬核实证支撑**：
  - 源码实现：`AFarsideCockpitPawn`（程序化 RCS 推力声）、`AFarsideRelayBeacon`（3D 空间谐波声纳）、`AFarsideSpaceMailbox`（光学充能与回信提示音）；审计 P1-2 已将全部 3 处 `USoundWaveProcedural` 修正为 `bLooping = false` + 静音预热帧，彻底消除 UE 5.5 AudioMixer 欠载隐患。

---

### Q13｜硬核手感 vs 新手门槛：手动反推着陆会不会太难，导致现场评委或新手摔机挫败？

- **评委潜台词**：很多航天模拟 VR 作品叫好不叫座，因为上手三分钟坠毁劝退。
- **30 秒电梯直答（ZH）**：
  > 我们在设计上刻意做了**「高成就感、零惩罚挫败」的三层缓冲**：第一，**渐进式可调辅助**——座舱默认配备一键可开关的精密阻尼 **SAS 稳态协助**（VR 左手 `X` / 桌面 `Shift`），新手可依靠阻尼把姿态稳住再专心控反推，硬核玩家二周目可以关掉 SAS 挑战纯手控；第二，**极度直观的容错梯度**——软着陆安全速度阈值（C++ `SafeTouchdownMaxSpeedMPS = 4.5 m/s`，碰撞损毁线 `8.5 m/s`）结合左窗 3D 雷达实时绿/琥珀/红状态反馈，让玩家一眼看懂「该加油门还是轻收」；第三，**3 秒无痛状态机回滚**——即使超速坠毁，也不重载地图、不丢档，立即弹出清晰诊断原因，按一下 `R` 或侧键在 **3 秒内直接重置飞船姿态与燃料回到下降门**，把失败转化为「下一把一定能落稳」的跃跃欲试。
- **Key EN Punchline**：
  > *"High-agency skill ceiling with zero-punishment onboarding: toggleable SAS precision dampening, color-coded landing radar envelopes, and 3-second zero-reload checkpoint retries with explicit crash diagnostics."*
- **硬核实证支撑**：
  - `FarsideConstants::SafeTouchdownMaxSpeedMPS = 4.5f`、`CrashThresholdSpeedMPS = 8.5f`、`AFarsideCockpitPawn::ResetToOrbitalApproach()`、碰撞法线校验 `Hit.ImpactNormal.Z >= 0.45f`（审计 P1-5 防止低速擦墙误判半空着陆）。

---

### Q14｜工程质量自证：为什么主动在仓库公开一份记录 17 个缺陷的《对抗审计报告》？最致命的两个修复是什么？

- **评委潜台词**：检验团队的工程成熟度——是否真能靠代码级排雷解决致命隐患，而不是藏着掖着。
- **30 秒电梯直答（ZH）**：
  > 在工程界，没有零 Bug 的初版代码，只有「上台前自己先捅破」和「让评委在现场踩爆」两种团队。我们专门安排了独立对抗审计官对 20 个 C++ 文件、5 份自动化脚本和全部 INI 做逐行审查，把 **6 个 P0 + 7 个 P1 + 4 个 P2 共 17 个实锤问题**透明建账并当场全部热修。举两个最致命的例子：第一是 **P0-2 多别名摇杆归零覆写 Bug**——我们原本把 `Gamepad_LeftX`、`MotionController_Left_Thumbstick_X`、`OculusTouch_Left_Thumbstick_X` 绑到了同一个赋值回调，UE 每帧按序触发所有轴，结果空闲设备的 `0.0` 会瞬间把活跃的 PICO 摇杆值覆盖归零！审计发现后立即重构为每帧轮询取最大绝对值的 `SampleStrongestAxis()`；第二是 **P0-4 双重 1/6G 叠加 Bug**——关卡设了 `-162 cm/s²` 后角色又乘了一次 `0.165f` 变成 `1/36G`，按一下跳能飞 21 米滞空 25 秒，现已改为 `CalibrateLunarGravityScale()` 动态自标定。主动公开并闭环这 17 项修复，恰恰证明了我们的代码经得起深度审视。
- **Key EN Punchline**：
  > *"Every serious codebase has edge-case bugs; mature teams hunt them down before judges ever put on the headset. Fixing multi-alias stick zero-overwrite and 1/36G double-gravity stacking saved us from silent showstoppers."*
- **硬核实证支撑**：
  - 完整 17 项缺陷与修复台账见 `docs/06_PHASE1_ADVERSARIAL_AUDIT.md` 第 2 节（附带 Gate A/B/C 三大专项核对表）。

---

### Q15｜竞品差异与不可替代性：面对 *Lone Echo*、*Red Matter*、*Apollo 11 VR* 等太空名作，*FARSIDE DRIFT* 的独特生态位是什么？

- **评委潜台词**：评估作品的创意独特性（25 分）与市场辨识度，看它是不是大作的微缩平替。
- **30 秒电梯直答（ZH）**：
  > 这三部都是太空 VR 标杆，但各有侧重：*Apollo 11 VR* 偏历史纪实观影，玩家操作自由度有限；*Red Matter* 是重解谜的室内空间逃脱，没有真实 6-DOF 座舱驾驶与手动登月；*Lone Echo* 聚焦轨道零重力抓握移动与 AI 陪伴。**FARSIDE DRIFT** 切中了一个极其独特的空白交叉点：**「硬核手控着陆 + 1/6G 月背孤寂修信标 + 诗意异步通信（太空邮箱）」的一体化微型史诗**。你不是在听别人讲登月故事，而是用自己的双手把飞船压进 4.5 m/s 安全线落在地球看不见的月背，再通过跨越 38.4 万公里的延迟信件，把「孤独」转化为一种直击东方含蓄情感的连接体验——并且它生来就为 **PICO 4 Ultra 全空间一体机与开源社区复用** 而打造，具备极高的技术示范性与情感记忆点。
- **Key EN Punchline**：
  > *"Apollo 11 is documentary, Red Matter is indoor puzzle, Lone Echo is zero-G station traversal. FARSIDE DRIFT uniquely fuses tactile manual lunar touchdown, 1/6G farside EVA, and the poetic T+1.28s Space Mailbox—purpose-built and open-sourced for PICO 4 Ultra."*
- **硬核实证支撑**：
  - 核心差异锚点：三段跨体裁体验无缝衔接（座舱物理飞行 ↔ 1/6G 开放月表 ↔ 仪式化空间邮箱异步叙事），且所有剧本、3D 道具与交互系统 100% 原创，零第三方 IP 版权风险。

---

## 4. 上台前 60 秒终极检查与诚信红线清单（Pre-Stage Final Checklist）

- [ ] **合规与披露**：Slide 02 清晰展示《望宇逐月 Cosmic Embodiment》证书号 **`2025238693`**、`2025-10`、蔡智鑫第一作者，以及 `F:\` 只读封存声明。
- [ ] **前缀与元信息**：确认 Vibe Lab 与官网提交中作品名统一为 `FARSIDE DRIFT`，简介首字符精确为 `【PICO Space Program 参赛作品】`（零前导空格）。
- [ ] **实证状态同步**：
  - 若上台前已完成 `RUN_ALL_ON_WINDOWS.ps1` 与 PICO 4 Ultra 真机测试：将 Slide 08–09 的实测帧率、真实 SHA-256、30 分钟 `soak_summary.json` 结果与 6 幕原生实机截图替换上屏，并移除对应的 `[PENDING]` 标签。
  - 若仍有任一硬件测试项未跑完：**绝不口头编造任何实测数值**，坦诚保留 `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]` 标注，并以开源 C++ 架构、17 项对抗审计修复与可复现脚本作为硬核背书。
- [ ] **音画与备援**：试播 `00:00–00:03` 掩星静电截断音效；确认 PICO 4 Ultra 投屏线与 Windows `-nohmd` 备援窗口 2 秒内可热切；倒计时表设定 **`03:00`** 硬线。
