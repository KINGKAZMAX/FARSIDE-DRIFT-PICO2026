# FARSIDE DRIFT — 游戏设计圣经（Game Design Bible）

> **文档版本**：v1.0（PICO Space Program 2026 竞赛基准版）  
> **作品名称**：**FARSIDE DRIFT**（中文副名：《月背漂流》）  
> **目标赛事**：PICO Space Program 2026（中国区）— https://spaceprogram-cn.picoxr.com/  
> **提交截止**：2026-12-19 09:00 UTC+8  
> **参赛赛道**：沉浸内容创作 · Unreal OpenXR SDK（PICO OS 6 / PICO 4 Ultra / Full Space Immersive VR）  
> **核心作者**：蔡智鑫（第一作者）

---

## 1. 项目元信息、历史获奖披露与工程诚信规范

### 1.1 项目配置与工程隔离基线

| 维度 | 规范定义 |
| :--- | :--- |
| **作品主标** | `FARSIDE DRIFT`（太空硬科幻第一人称沉浸体验） |
| **引擎版本** | Unreal Engine 5.5（Windows 引擎路径：`D:\Program Files\Epic Games\UE_5.5`） |
| **目标运行环境** | 主平台：PICO 4 Ultra / PICO OS 6（Android ARM64 Vulkan + OpenXR）；双端验证平台：Windows 桌面键鼠模式（`-nohmd`） |
| **原获奖工程（只读封存）** | `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject`（**严禁修改任何文件**） |
| **竞赛工作副本** | `G:\PICO_Moon_2026`（基于原工程隔离克隆并重构为 Android ARM64 Vulkan + OpenXR 架构） |
| **代码与文档管理** | GitHub 仓库 + 可追溯 Commit ID + Vibe Lab 资产管线留档 |
| **体验时长与重玩性** | 单周目完整 7 幕流程 24–34 分钟；支持多结局分支重玩与 30 分钟连续无故障稳定运行 |

### 1.2 历史获奖作品如实披露（遵循官方竞赛合规条款）

根据 PICO Space Program 2026 赛事原创性与历史作品披露规则，本项目在此完整、如实声明其前身艺术与技术积累来源：

- **前身获奖作品名称**：《望宇逐月 Cosmic Embodiment》（原工程目录名：`SpaceVR_ShouBing` / 展示副名：`MOON GAZING`）
- **获奖记录**：第十三届全国大学生数字媒体科技作品及创意竞赛 全国总决赛三等奖（国际赛）
- **获奖时间与证书编号**：2025 年 10 月，证书编号 `2025238693`
- **作者署名**：蔡智鑫（第一作者，排名第 1）
- **复核边界**：原工程资产清单已由 `Manifest_UFSFiles_Win64.txt` 实据核验，包含 `SCI_FI_Moon_Base/Maps/SpaceVR.umap`、`Brushify/Maps/Moon/Moon.umap` 以及 `missiontominerva` (1501)、`SCI_FI_Moon_Base` (1484)、`Brushify` (517)、`SpaceStation` (463)、`DynamicFlight` (140)、`Astronauts_Pack` (105)、`FirstPerson` (`BP_FirstPersonCharacter`, `BP_FirstPersonCharacter_fly`)、`Earth`、`8k_stars_milky_way`、`VRTemplate` 等环境与基础资产包。**FARSIDE DRIFT** 并非原 PC 展陈版《望宇逐月》的简单移植，而是围绕 PICO OS 6 一体机 VR 特性重构的全新七幕叙事玩法作品（详见第 2.3 节结构化差异矩阵）。

### 1.3 关键工程构建陷阱与跨平台隔离策略（CRITICAL BUILD TRAP）

通过审计原工程配置发现，原 PC 展陈项目启用了多个 **仅限 Win64 平台** 的 NVIDIA 渲染增强插件：

- `DLSS`、`NIS`、`StreamlineCore`、`StreamlineDLSSG`、`StreamlineDeepDVC`、`StreamlineReflex`、`DLSSMoviePipelineSupport`

若直接向 Android ARM64 Vulkan 目标打包，上述插件将触发 UBT（Unreal Build Tool）编译/链接失败或 APK 启动崩溃。因此在 `G:\PICO_Moon_2026` 工作副本中必须执行以下硬性隔离：

1. 在 `.uproject` 中为所有 NVIDIA/Streamline 插件显式限定 `"SupportedTargetPlatforms": ["Win64"]`，或直接创建无 Win64 专有插件依赖的移动端 Clean 配置分支。
2. 在 `Config/Android/AndroidEngine.ini` 中禁用 PC 端独占后处理管线（Lumen/Nanite/Virtual Shadow Maps/Ray Tracing），切换为 Mobile Forward Shading + MSAA 4x + Mobile Multi-View（Single-Pass Stereo）+ Fixed Foveated Rendering（FFR）。
3. 本项打包与真机验证当前标记为 `[PENDING WINDOWS EXECUTION]` 与 `[PENDING HEADSET TEST]`。

### 1.4 诚信验证标注规范（Honesty Rule）

本设计圣经与所有伴生文档严格遵守实证原则：**绝不捏造任何尚未执行的测试结论、FPS 曲线、内存占用或真机评测结果**。凡涉及 Windows UE 5.5 实际构建、性能分析、包体生成或 PICO 4 Ultra 真机穿戴测试的内容，一律显式标注：

- `[PENDING WINDOWS EXECUTION]` — 需在 Windows 工作站（UE 5.5 / `G:\PICO_Moon_2026`）执行并回填实测日志
- `[PENDING HEADSET TEST]` — 需在 PICO 4 Ultra（PICO OS 6）真机上实测并回填帧率、体感舒适度与 30 分钟长测记录

---

## 2. 核心设计支柱与差异化演进（Core Pillars & Diff Proof）

### 2.1 高概念定位（High Concept）与美学锚点

> **FARSIDE DRIFT** 是一款第一人称硬科幻 VR 太空飞行与月背孤寂探索体验。你在轨道故障中切入失去地球联络的月球背面，依靠双手触碰物理仪表完成手动反推着陆，在 1/6G 寂静月面上徒步修复三座中继信标，并通过标志性的「太空邮箱」把月背证物与亲笔立场发往 38.4 万公里之外的地球——在等待延迟回信的静默里，决定自己返航、留守还是化作漂流信标。

**原创美学参考（严格原创世界观、脚本与资产，不使用任何受版权保护 IP）**：

- **轨道张力与孤寂声场**：借鉴硬科幻宇航电影（如 *Gravity* 所展现的轨道物理孤绝感）的声学克制原则——真空外部彻底无声，只留宇航服内的呼吸声、微弱心跳、头盔接触壳体传来的低频金属震动，以及失控旋转被微推进器一点点拽回零点时的屏息张力。
- **物理座舱与冷峻明暗**：借鉴登月纪实美学（如 *First Man* 的狭小仪表触感与高反差月面硬光影）——深邃的黑空与几乎没有大气散射的锐利太阳阴影截止线（Terminator），叠加可真实抓握拨动的座舱摇杆、节流推杆与带微弱模拟扫描线的空间全息窗。

### 2.2 四大核心设计支柱

1. **防晕可触的物理座舱驾驶（Tactile Zero-G Cockpit & Retro-Burn）**：用真实可抓握的物理推杆与摇杆，结合固定座舱参考笼和动态舒适渐晕，将传统 VR 中最容易致晕的轨道旋转与着陆下降，转化为精准、有分量的「手动仪表操控爽感」。
2. **1/6G 月背孤寂 EVA 与空间信号工程（Low-G EVA & Relay Line-of-Sight）**：离开座舱踏入 1/6G 低重力艾特肯脊前哨站，在氧气与电量约束下追踪受损链路、徒手更换陀螺稳定核心、对准拉格朗日 L2 轨道通信角，并拼凑前哨站封存的真相。
3. **空间多窗口 UI 与「太空邮箱」异步情感交互（Multi-Window Spatial UI & Space Mailbox）**：将空间计算多窗口范式（3 联悬浮可重排座舱窗口 + EVA 腕部全息终端）与高仪式感的「太空邮箱」深度融合——发信不是点一下弹窗，而是插证物、选立场、落附言、拉下实体发射闸并目送激光脉冲跨月升空。
4. **移动 VR 工程闭环与桌面双端对等（Mobile VR Stability & `-nohmd` Parity）**：面向 PICO 4 Ultra 移动芯片做 Vulkan/ASTC/Draw-Call 预算治理，内置原子存档与 3 秒无痛失败重试，同时保持 Windows 桌面 `-nohmd` 键鼠全流程 100% 等效可测。

### 2.3 与前身作品《望宇逐月》的结构化差异证明（Diff Proof Matrix）

| 评估维度 | 前身作品《望宇逐月 Cosmic Embodiment》(2025) | 本届新作《FARSIDE DRIFT》(2026) | 新增与重构判定 |
| :--- | :--- | :--- | :--- |
| **目标硬件与平台** | PC VR / 高端桌面独立显卡（依赖 Win64 NVIDIA DLSS / Streamline 插件） | PICO 4 Ultra / PICO OS 6 原生 Android ARM64 Vulkan + OpenXR（兼顾 Windows `-nohmd` 测试） | **架构级重构**：剥离 Win64-only 插件，全面转入移动 VR 管线 |
| **核心玩法结构** | 以场景漫游、空间观赏、自由飞行展示（`BP_FirstPersonCharacter_fly`）为主的线性展陈体验 | 完整 **7 幕闭环玩法**：座舱苏醒 → 惯性漂移与月背黑障 → 手动反推着陆 → 1/6G EVA 三节点中继修复 → 太空邮箱发信 → 地球延迟回信 → 三重分支结局 | **100% 全新核心玩法循环** |
| **飞行与着陆机制** | 简化自由飞行/无约束视角移动 | 3 轴 RCS 阻尼稳态控制 + 手动节流阀反推制动 + 垂直/水平速度与着陆坡度物理判定 + 坠毁回放与 3 秒无痛检查点重试 | **100% 全新物理驾驶与失败恢复系统** |
| **空间 UI 与多窗口** | 基础单平面提示或少量世界 UI | **座舱 3 联可交互悬浮空间窗口**（可近距戳按、射线操作、抓握重排/停靠、专注模式收起）+ **EVA 腕部抬手唤出全息终端** | **100% 全新空间交互范式** |
| **核心情感交互与叙事** | 侧重「望宇」抒情意象与单线展示，无分支抉择 | 全新原创双语硬科幻剧本、**3 份可收集月面证物**、**太空邮箱自定义拼装发信**、**3 封动态地球延迟回信**与 **3 个可玩实体结局** | **100% 全新叙事、证物与结局系统** |
| **英雄级 3D 道具** | 复用既有商店环境素材包（`SCI_FI_Moon_Base`, `Brushify`, `SpaceStation` 等） | 保留优化后的环境底盘，新增 **3 件 Tripo H3.5 (`v3.5-20261108`) 生成并离线减面烘焙的原创英雄交互道具**（太空邮箱终端、轨道中继核心、受损陀螺推进器） | **核心交互视觉锚点全新原创** |
| **系统健壮性与存档** | 展陈单次体验，无原子化持久化存档与长时稳态治理 | **原子化安全存档（`.tmp` + CRC + `.bak`）**、7 节点检查点、摘镜/恢复生命周期挂起保护、30 分钟连续运行内存池治理 | **100% 全新产品级工程底座** |
| **资产复用透明度** | 原工程资产库 | 明确复用并面向移动端减面重烘焙的资产：`SCI_FI_Moon_Base`（前哨建筑、门、氧气站、发电站、漫游车）、`Brushify` 月面地形、`SpaceStation` / `DynamicFlight` 座舱基础骨架、`Astronauts_Pack`、`Earth`、`8k_stars_milky_way` | **完全透明披露，清晰区分复用与原创** |

---

## 3. 完整七幕可玩主循环（Complete 7-Act Playable Loop）

### 3.1 全局玩法状态机与存档检查点拓扑

```mermaid
flowchart TD
    BOOT["启动 / 坐站校准与舒适度预设"] --> A1["Act 01: 轨道苏醒与座舱遥测 (CP_01)"]
    A1 --> A2["Act 02: 惯性漂移与月背黑障 (CP_02)"]
    A2 --> A3["Act 03: 手动反推制动与月面软着陆 (CP_03)"]
    A3 -->|着陆超速 / 倾覆 / 燃料耗尽| FAIL_L["失事冲击诊断 -> 3秒无痛回滚 CP_03"]
    FAIL_L --> A3
    A3 -->|软着陆达标| A4["Act 04: 1/6G低重力EVA与三节点中继校准 (CP_04)"]
    A4 -->|耗氧耗尽 / 校准热熔断| FAIL_E["生命维持告警 -> 3秒回滚最近EVA检查点"]
    FAIL_E --> A4
    A4 -->|3座中继锁相 + 0至3份证物| A5["Act 05: 太空邮箱证物筛选与求救发送 (CP_05)"]
    A5 --> A6["Act 06: 延迟地球回信与分支抉择 (CP_06)"]
    A6 -->|选择 A: 轨道返航| END_A["Act 07-A: 轨道返航终章 (CP_07)"]
    A6 -->|选择 B: 月背守望| END_B["Act 07-B: 月背守望终章 (CP_07)"]
    A6 -->|选择 C: 漂流信标| END_C["Act 07-C: 漂流信标终章 (CP_07)"]
    END_A --> DEBRIEF["任务结算 / 结局图鉴 / 原子存档"]
    END_B --> DEBRIEF
    END_C --> DEBRIEF
    DEBRIEF -->|分支快速重玩| A5
    DEBRIEF -->|自由巡航 / 二周目硬核| A1
```

### 3.2 七幕逐幕详细设计规格

#### Act 01：轨道苏醒与座舱遥测（Orbital Wake & Cockpit Telemetry）
- **预计时长**：2–3 分钟
- **场景与复用资产映射**：近月低轨（高度 ~110 km）；基于 `SpaceStation` 与 `DynamicFlight` 轻量化重构的「暮光四号（Dusk-4）」单人着陆器密封座舱，外部挂载 `8k_stars_milky_way` 星空穹顶、`Earth` 远景行星与月球背面边缘曲率。
- **核心目标**：完成 VR 坐/站姿视野基准校准，按航空检查单依次唤醒三联空间悬浮窗，确认主推进与姿控系统状态。
- **核心交互步骤**：
  1. 视线校准：按住右手菜单/校准键（或桌面 `C`）对齐驾驶位眼高。
  2. 物理唤醒：伸手拨动头顶/中控物理开关 `SW_MainBus`（主母线）与 `SW_HoloArray`（全息窗口阵列），触发 Window L / C / R 依次展开入位。
  3. 多窗口初体验：允许玩家按需微调左右辅助窗口角度，测试近场戳按「自检确认（ACK）」。
  4. 突发故障钩子：惯性测量单元（IMU）报告姿态陀螺过热，`VESTA-7` 触发红灯告警，飞船在无指令下发生可控低频偏航漂移，自然切入 Act 02。
- **自动存档点**：`CP_01_ORBIT_WAKE`（唤醒完成后写入）。

#### Act 02：惯性漂移与月背黑障（Inertial Drift & Farside Comms Blackout）
- **预计时长**：3–4 分钟
- **场景与资产映射**：轨道高度逐步降至 ~65 km，月球巨大而冰冷的晨昏线从下方掠过；`Earth` 缓缓下沉至月平线后方，光线从地照泛蓝转为纯白硬太阳光与死黑阴影。
- **核心目标**：在地球通信即将因月体遮挡中断（LOS, Loss of Signal）的最后 90 秒内接收地面应急指令，并通过手动 RCS 冷气推进器消除 3 轴残余漂移角速度，切入安全下降走廊。
- **核心物理与交互机制**：
  - 玩家握持右手姿态摇杆（或左摇杆+姿态键）喷射冷气微推，配合 Window L 上的 3D 姿态球（Navball）将俯仰/偏航/滚转速率收敛至 `≤ 1.5°/s` 的绿色稳态框。
  - **严格防晕设计**：最大漂移角速度被物理限幅在 `≤ 14°/s`（绝不出现剧烈滚筒翻滚），且一旦角速度超过 `4°/s` 即平滑启动动态舒适渐晕，同时稳固的金属座舱框提供强静止参照。
  - **标志性演出高光**：地球彻底没入月背地平线瞬间，周岚的语音从清晰变为多普勒频偏与白噪声彻底静默，Window C 信号柱归零并跳出冷峻的 `LOS — FARSIDE BLACKOUT` 标识。
- **失败与重试**：若 150 秒内未将姿态收敛进走廊，飞船触发自动安全锁定提示并允许 3 秒回滚至 `CP_02_BLACKOUT_ENTRY`（或开启「辅助阻尼 SAS 协助」辅助选项防止新手卡关）。
- **自动存档点**：`CP_02_BLACKOUT_ENTRY`。

#### Act 03：手动反推制动与月面软着陆（Manual Retro-Burn & Lunar Touchdown）
- **预计时长**：3–5 分钟
- **场景与资产映射**：高度 2,000 m → 0 m 下降走廊；下方平滑过渡显现 `Brushify/Maps/Moon/Moon.umap` 与 `SCI_FI_Moon_Base` 融合改造的 **艾特肯脊四号前哨站（Outpost 04）** 着陆坪（由 `BP_Outdoor_Floodlight_01` 提供暗影中的微弱频闪导向灯）。
- **核心目标**：手动控制左手反推节流推杆（Throttle Lever）与右手水平平移/姿态微调，抵消 1/6G 下落速度与横向残余漂移，在燃料耗尽前实现软着陆。
- **着陆物理判定参数表**：

| 指标 | 完美软着陆（Green） | 粗糙硬着陆但存活（Amber） | 失事坠毁触发重试（Red） |
| :--- | :--- | :--- | :--- |
| 垂直触地速度 `|v_z|` | `≤ 2.2 m/s` | `2.2 – 3.8 m/s` | `> 3.8 m/s` |
| 水平漂移速度 `|v_xy|` | `≤ 1.2 m/s` | `1.2 – 2.5 m/s` | `> 2.5 m/s` |
| 机体着陆倾角 | `≤ 8°` | `8° – 14°` | `> 14°` |
| 触地剩余推进剂 | `≥ 12%` | `1% – 11%` | `0%` 且高度 `> 15m` |

- **交互与辅助设计**：
  - Window L 切换为 3D 月面激光测高雷达，实时投射着陆脚印预测环与坡度热力点。
  - 提供「专注着陆模式」快捷键（一键半透明折收左右辅窗，仅保留抬头平视速度矢量与高度读数，最大化前窗视野）。
  - **无痛失败重试**：触发 Red 失事条件时，画面短促震动（不翻转头显相机，仅座舱微抖 + 仪表红闪 + 冲击骨传导闷响），弹出失事诊断窗（清晰标注失速原因，如「垂直速度过高：5.4 m/s」），按下 **「3 秒回滚下降门（Retry Descent）」** 无需重载大地图，直接重置飞船 Transform 与燃料参数至 `CP_03_DESCENT_GATE`。
- **自动存档点**：`CP_03_DESCENT_GATE`（进入 2,000m 走廊前）与 `CP_03_TOUCHDOWN_OK`（成功着陆并熄火后）。

#### Act 04：1/6G 低重力 EVA 与三节点中继校准（Low-G EVA & 3-Node Relay Alignment）
- **预计时长**：7–10 分钟
- **场景与复用资产映射**：开放式月背前哨站区块（约 220m × 220m 有效可探索活动半径，边界设温和地形陨石坑壁与信号衰减警告）；整合改造以下现有资产：
  - 主前哨站建筑与气闸：`BP_Station_01`、`BP_Sliding_Door*`
  - 生命维持补给：`BP_Oxygen_Station_Wall`（月面紧急充氧桩）
  - 能源区：`BP_Power_Generator`（越冬发电机组）
  - 勘探采矿区：`BP_Mining_Station`（钻探井）
  - 废置月面车：`BP_Lunar_Roving_Vehicle` / `BP_Rover_Moon`（路标与叙事细节）
  - 照明引导：`BP_Outdoor_Floodlight_01`
  - **新增英雄道具**：`SM_Hero_LunarRelay_Core`（分布于 3 座中继塔）、`SM_Hero_DamagedGyro_Thruster`（在 Node Gamma 需徒手拆卸损坏件并换装备用件）。
- **核心目标**：
  1. 从着陆器气闸减压出舱（首次体验完全真空与骨传导月尘脚步声），适配 1/6G 低重力移动与腕部全息终端（Wrist Holo-Terminal）。
  2. 沿荧光铺设的引导电缆依次修复并校准 3 座轨道中继节点，打通「月背 → L2 虚拟中继星 → 地球」链路：
     - **Node Alpha（供电稳压站，邻近 `BP_Power_Generator`）**：合上物理隔离开关、拖动电压相位滑块使两条波形重合（允许容差 ±6%）。
     - **Node Beta（高地定向阵列，邻近 `BP_Mining_Station` 边缘脊线）**：双手旋转物理方位/俯仰手轮（Twist-Knob），听取空间音频中的载波谐波频率，从低沉杂音收敛为清澈纯音共振，锁定拉格朗日 L2 中继仰角。
     - **Node Gamma（主信标稳定塔，邻近 `BP_Lunar_Roving_Vehicle` 东侧高台）**：拆下烧蚀的受损陀螺推进器模块（`SM_Hero_DamagedGyro_Thruster`），从应急补给箱取出完好模块插入卡槽并顺时针锁紧 90°，完成 3 节点网状同步。
  3. **可选但强激励探索 — 收集 3 份月面证物（Lunar Evidence Artifacts）**：
     - `EVD-01 黑匣子微震频谱磁芯`（`BP_Mining_Station` 钻探控制箱旁）
     - `EVD-02 封存气闸舱交接日志`（`BP_Lunar_Roving_Vehicle` 旁储物舱 / 前哨外部气闸控制台）
     - `EVD-03 原初太阳风氦晶样本舱`（`BP_Power_Generator` 低温冷凝槽内）
- **生命维持与失败机制**：EVA 氧气默认续航足以从容探索约 12 分钟，且每处 `BP_Oxygen_Station_Wall` 可一键补满至 100%，确保探索压力适中不焦躁；若氧气归零，渐黑晕厥并无痛回滚至最近节点完成后的检查点（已收集证物与已完成节点不丢失！）。
- **自动存档点**：`CP_04_EVA_START` 及每完成 1 座中继节点自动增量落盘（`CP_04_NODE_1/2/3`）。

#### Act 05：太空邮箱证物筛选与求救数据包发送（Space Mailbox Evidence Selection & Distress Dispatch）
- **预计时长**：3–4 分钟
- **场景与资产映射**：进入前哨站通信核心舱（`BP_Station_01` 内部加压区），中央矗立着全作最具视觉与情感辨识度的核心交互装置——由 Tripo H3.5 生成并精修的 **「太空邮箱终端（`SM_Hero_SpaceMailbox_Terminal`）」**。
- **核心仪式化交互四步曲**：
  1. **证物物理插槽装填**：玩家将收集到的 0–3 份月面证物胶囊，依次拖入/点击装载进太空邮箱左侧的光学扫描槽；每次装填都会在中间 3D 悬浮窗展开该证物的波形图谱与核心摘要。
  2. **选择核心求救/汇报立场（决定分支倾向）**：在主空间面板点选三项立场卡之一：
     - `[A] 申请紧急轨道返航窗口（Return Priority）`
     - `[B] 报告深层异常并申请越冬留守（Farside Watch）`
     - `[C] 封存全量数据并启动自主漂流信标弹射（Drift Beacon）`
  3. **附加个人寄语（Personal Postscript）**：从 3 段高度凝练的私人附言中选择一段编入电文尾帧（如致家人、致地面旧友、或致下一位抵达月背的人），赋予这封太空邮件真实的温度。
  4. **实体拉闸发送与光行时演出**：右手紧握太空邮箱右侧的橙黑条纹 **实体发射拉闸（Pull-Lever）** 向下拉到底并听到清脆机械锁扣声；顶部光学发射筒亮起琥珀光柱，空间多窗口同步显示窄带激光向 L2 中继星发射、38.4 万公里往返光行时 + 地面解包等待倒计时。
- **自动存档点**：`CP_05_MAILBOX_READY`（进入邮箱室时，供后续结局重玩直接切入）与 `CP_05_PACKET_SENT`（发送完成后）。

#### Act 06：延迟地球回信与分支抉择（Delayed Earth Reply & Branching Choice）
- **预计时长**：3–4 分钟
- **场景与演出**：发信后进入约 20 秒的「深空静默期」（设计为可呼吸、可环顾窗外星空的情绪沉淀段，避免冗长枯燥）；随后通信舱中继接收灯亮起绿光，空间窗口展开一封由 **家园台（周岚）** 与地面决策组发回的 **地球延迟回信**。
- **动态响应设计**：
  - 回信正文根据玩家在 Act 05 所选立场呈现 3 套核心版本，并根据玩家上传的证物数量（`0 / 1–2 / 3`）动态插入 **证物专项附注（Evidence Addendum）** 与科研评级反馈（让探索行为获得实打实的剧情反馈）。
  - 地面回信给出清晰的风险评估与官方授权建议，但把最终决定权交还给在月背现场的玩家本人。
- **最终不可逆执行确认**：玩家回到着陆器主控或核心舱总控面板，推上对应分支协议的物理安全盖并按下执行按钮，锁定三大可玩终章之一：
  - **Protocol A**：点燃上升段反推引擎 → `Act 07-A：轨道返航（Orbital Return）`
  - **Protocol B**：接通越冬核电母线并点亮前哨站全区泛光灯 → `Act 07-B：月背守望（Farside Watch）`
  - **Protocol C**：释放证物转移舱进入地月弹射轨，本体切入低功耗近月灯塔轨道 → `Act 07-C：漂流信标（Drift Beacon）`
- **自动存档点**：`CP_06_EARTH_REPLY`（接收回信后，玩家可在通关后一键读此节点体验全部 3 个结局）。

#### Act 07：终章演算、原子结算与可重玩循环（Ending Sequence, Save/Retry/Replay）
- **预计时长**：3–5 分钟
- **三大可玩终章概要（详细剧本见 `02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md`）**：
  - **Ending A — 轨道返航（Orbital Return）**：手动拉起上升油门，随着舱体震动脱离艾特肯脊；飞船爬升越过月背黑障边缘，湛蓝的 `Earth` 从漆黑月平线上缓缓升起，地球无线电在一阵温暖的静电之后清晰响起。
  - **Ending B — 月背守望（Farside Watch）**：立于前哨站观景窗前，随着你合下越冬总闸，整座艾特肯脊基地的 `BP_Outdoor_Floodlight_01` 与通信塔群在漆黑月夜中逐排点亮；太空邮箱转为自动周期信标，在荒芜月背上守住一盏属于人类探索者的灯。
  - **Ending C — 漂流信标（Drift Beacon）**：你将承载 3 份证物的载荷舱送往地月转移轨，自己在近月极轨中关闭多余照明、保留一颗规律跳动的射频信标；窗外星河缓慢旋过，地球远程救援应答码穿透静电点亮了你的腕表终端。
- **任务结算与重玩激励**：
  - 空间悬浮面板展示本次任务数据卡：着陆精度评级（S/A/B）、EVA 耗氧效率、中继校准耗时、月面证物收集数（`X/3`）、结局图鉴解锁进度（`X/3`）。
  - 提供三大一键操作：**「回到太空邮箱（重选分支）」**、**「开启硬核着陆二周目（关闭 SAS 辅助）」**、**「月背自由巡航模式（适合 30 分钟连续压力与自由探索）」**。

---

## 4. 原子化存档、生命周期恢复与 30 分钟长稳工程架构

为满足官方硬性准入门槛（安装/启动/退出/恢复干净无异常、连续 30 分钟运行无崩溃/卡死/数据丢失），设计如下持久化与稳态方案：

### 4.1 原子化存档写入流水线（Atomic Save Pipeline）

```mermaid
flowchart LR
    DATA["构建 FFarsideSaveData 快照"] --> HASH["计算 Payload CRC32 校验和"]
    HASH --> TMP["写入 Farside_Slot0.sav.tmp"]
    TMP --> VERIFY["回读校验字节长度与 CRC32"]
    VERIFY -->|通过| BACKUP["备份现有 .sav 为 .sav.bak"]
    BACKUP --> RENAME["原子替换 .sav.tmp -> .sav"]
    VERIFY -->|失败| ABORT["丢弃 .tmp 并保留既有合法 .sav"]
```

- **读档自愈**：启动加载时优先读取主存档 `.sav` 并校验 `SchemaVersion` 与 `CRC32`；若检测到截断损坏（例如运行中强杀进程或断电），自动无缝回退加载 `.sav.bak` 并在日志中记录恢复事件，绝不白屏崩溃或清空进度。
- **核心数据结构（`FFarsideSaveData`）**：

| 字段名 | 类型 | 说明 |
| :--- | :--- | :--- |
| `SchemaVersion` | `int32` | 存档架构版本（初始 `1`），保障后续热更向前兼容 |
| `CurrentAct` | `EFarsideAct` | 当前幕次（`Act01` – `Act07`） |
| `CheckpointId` | `FName` | 最近原子检查点（`CP_01` – `CP_07`） |
| `LandingFuelRatio` | `float` | 着陆段推进剂余量（`0.0 – 1.0`） |
| `EvaOxygenRatio` | `float` | EVA 氧气余量（`0.0 – 1.0`） |
| `RelayNodeMask` | `uint8` | 3 位掩码，标记 Node Alpha / Beta / Gamma 修复锁相状态 |
| `EvidenceBitmask` | `uint8` | 3 位掩码，标记 `EVD-01` / `EVD-02` / `EVD-03` 收集状态 |
| `MailboxStance` | `EMailboxStance` | 已选核心立场（Return / Stay / Drift） |
| `MailboxPostscriptId` | `int32` | 已选私人附言索引（`0 – 2`） |
| `UnlockedEndingsMask` | `uint8` | 跨周目保留的 3 位结局图鉴解锁掩码 |
| `ComfortSettings` | `FComfortConfig` | 渐晕档位、转向模式（Snap/Smooth）、转向角度、字幕位置、坐/站模式 |
| `TotalSessionSeconds` | `double` | 累计安全运行计时 |

### 4.2 30 分钟连续运行与 PICO OS 生命周期治理

- **零热加载关卡切换策略**：利用 UE 5.5 轻量级子关卡流式加载（Sublevel Streaming）管理「轨道座舱子层」与「艾特肯月面子层」，失败重试直接重置 Actor 状态机与物理组件速度，**避免反复 `OpenLevel` 引发的移动端 Vulkan 显存碎片与 GC 卡顿**。
- **摘镜休眠与恢复（Resume Safety）**：绑定 `FCoreDelegates::ApplicationWillEnterBackgroundDelegate` 与 `ApplicationHasEnteredForegroundDelegate`：
  - 摘镜/切后台瞬间：冻结物理时间步、静音非关键循环音效、触发一次轻量级异步原子存档。
  - 戴镜/切回前台：自动恢复渲染与 OpenXR 跟踪姿态，不产生 1 帧大 `DeltaTime` 物理飞出（强制 `MaxPhysicsDeltaTime = 0.033f`）。
- **验证状态**：30 分钟连续运行与 PICO OS 摘镜/恢复测试当前为 `[PENDING HEADSET TEST]`；Windows `-nohmd` 30 分钟自动化巡检为 `[PENDING WINDOWS EXECUTION]`。

---

## 5. 叙事内多窗口空间 UI 与腕部全息终端（Spatial Multi-Window UI）

本模块直接对标赛事评审中 **「空间交互、多窗口 / 3D 空间界面与空间音频（15 分）」** 的核心得分项，摒弃传统贴脸 2D HUD，全部界面均以符合人因工学的真实空间 3D 载体呈现。

### 5.1 座舱三联可交互悬浮空间窗口系统

```mermaid
flowchart LR
    WL["Window L (左翼 -34°)<br/>3D 姿态球 + 激光着陆雷达<br/>支持拖拽微调 / 缩放"] --- WC["Window C (主中控 0°)<br/>航电遥测 + 中继 SNR + 字幕安全区<br/>联动实体仪表台"]
    WC --- WR["Window R (右翼 +34°)<br/>太空邮箱档案 + 证物3D检视<br/>+ 舒适度快捷开关"]
```

| 空间窗口 | 默认空间坐标（相对驾驶眼位） | 核心信息与 3D 控件 | 玩家空间交互能力 |
| :--- | :--- | :--- | :--- |
| **Window L：姿态与着陆雷达窗** | 距眼 `1.25m`，偏左 `-34°`，微仰 `-4°`，宽 `0.58m` | 3D 可旋转姿态球（Navball）、三维速度矢量箭、月面等高线着陆坡度网格、目标走廊包络圈 | 远距射线点击切换雷达比例尺；抓握顶部把手（Grab Handle）可在座舱导轨弧线上微调倾角与停靠（Snap-Dock） |
| **Window C：主控遥测与任务窗** | 距眼 `1.30m`，正中 `0°`，俯角 `-12°`（不遮挡前窗视野），宽 `0.68m` | 主推进剂条、RCS 压力、地月中继信噪比（dB）、当前目标步骤、双语字幕安全显示区 | 近场手指直接戳按（Direct Poke）确认检查单、拉取任务详情；一键切换「专注驾驶模式（Focus Mode）」将 L/R 窗口折收为细边框 |
| **Window R：太空邮箱与系统窗** | 距眼 `1.25m`，偏右 `+34°`，微仰 `-4°`，宽 `0.58m` | 证物 3D 旋转检视台、地球延迟回信阅读器、失败历史诊断记录、VR 舒适度实时调节滑块（渐晕/转向/坐站校准） | 支持近场捏合旋转 3D 证物模型、翻页阅读回信、无须退出暂停界面即可即时调整防晕设置 |

**XR 视觉舒适与排版规范**：
- 视距恒定控制在 `1.15m – 1.60m`（与前窗近景参考物焦深协调，缓解辐辏-调节冲突 VAC）。
- 正文字号不小于 `26 dmm`（约 `1.4°` 视角），关键告警数字 `≥ 44 dmm`，所有面板采用非纯白微透明深空底板（`#0B1118`，不透明度 `84%`）加 1px 柔和边缘描边，杜绝 OLED/LCD 刺眼眩光与边缘锯齿闪烁（Shimmer）。
- 全面板支持 **双交互通道**：远距手柄激光射线（Far Ray + 悬浮微震动反馈）与近距直接触碰（Near Poke Collider + 清脆微触感脉冲）。

### 5.2 EVA 腕部全息终端（Wrist Holo-Terminal）

进入月面 EVA（Act 04）后，座舱三联窗自动隐藏，切换为贴合宇航服左小臂的 **腕部弧面全息终端**：

- **自然抬手唤出**：当左手掌心/小臂法线朝向头显视线夹角满足 `dot(WristUp, ToHead) > 0.65` 且距离在 `0.22m – 0.55m` 区间时，0.18 秒平滑淡入展开；垂手即静默收起，不遮挡广袤月面视野。
- **三枚微标签页（右手食指近场直接戳切）**：
  1. `LIFE`（生命维持）：剩余氧气百分比、宇航服温度、最近 `BP_Oxygen_Station_Wall` 补给方位。
  2. `RELAY`（中继罗盘）：Node Alpha / Beta / Gamma 相对方位角、直线距离与实时信号锁相状态；点击可临时在身前 `1.2m` 处「钉住（Pin）」一块便携 3D 前哨站全息俯视图窗口。
  3. `EVID`（证物与邮箱包）：已收集证物槽位（`0/3 – 3/3`）及单件语音回放按钮。

### 5.3 座舱与月面物理交互件清单

| 物理件 ID | 所在场景 | 交互方式 | 触觉与空间音频联动 |
| :--- | :--- | :--- | :--- |
| `SW_MainBus` / `SW_HoloArray` | 座舱中控 | 近场拨动开关（Poke-Toggle） | 短促高频率手柄微震（15ms）+ 金属拨片清脆咔哒声 |
| `CTRL_ThrottleLever` | 座舱左侧 | 抓握前后推拉（Grab-Slide, 0–100%） | 随推力百分比递增的连续低频次声震动 + 舱体传导推进器轰鸣 |
| `CTRL_AttitudeStick` | 座舱右侧 | 抓握 3 轴倾斜（Grab-Tilt） | 每次冷气喷射脉冲触发 25ms 干脆震动 + 左右定向 RCS 嘶鸣 |
| `KNOB_RelayAzimuth` / `Elev` | 月面 Node Beta | 双手抓握旋拧（Twist-Knob） | 棘轮刻度逐格轻震 + 谐波锁相共鸣音由杂波转为纯音 |
| `SLOT_GyroCore` | 月面 Node Gamma | 抓握拔出损坏件 → 对准卡槽插入旋转 90° | 磁吸到位重击震动 + 陀螺加速运转微鸣 |
| `LEVER_MailboxDispatch` | 太空邮箱终端 | 紧握向下拉满行程（Pull-Lever） | 阻尼递增至底部锁扣双脉冲震动 + 光学充能升调脉冲 |

---

## 6. VR 舒适度与防晕动症工程设计（VR Comfort Engineering）

太空失重与低重力跳跃是 VR 晕动症的高发雷区。**FARSIDE DRIFT** 从底层相机物理与视觉感知双管齐下，确保评审与普通玩家连续体验 30 分钟依然保持舒适：

1. **座舱固定视觉参考笼（Cockpit Reference Cage）**：座舱粗厚的结构立柱、顶部防眩护板、下方物理仪表台与头盔外缘暗角在全飞行段提供强静止参照系，将 6DoF 视觉流限制在窗外视野区间，大幅降低视觉-前庭冲突。
2. **动态角速度/加速度渐晕（Dynamic FOV Vignette）**：
   - 在后处理材质中实时读取玩家世界角速度 `|ω|` 与线加速度 `|a|`，平滑收缩周边暗角内径（启动响应时间 `120ms`，消除恢复时间 `260ms`，杜绝生硬闪黑）。
   - 提供 4 档即时可调预设：**强护眼（Strong）/ 平衡默认（Balanced，默认开启）/ 轻度（Subtle）/ 关闭（Off）**。
3. **1/6G 弹跳弧线阻尼与地平线绝对锁定（1/6G Arc Damping & Horizon Lock）**：
   - 月面行走与轻跃采用模拟 1/6G 体感曲线：起跳速度受控，最高跃起高度限制在 `1.6m – 2.1m`，落地瞬间由宇航服腿部减震器吸收，**绝不对 HMD 相机叠加镜头晃动、强制旋转（Forced Roll/Pitch）或剧烈上下颠簸**。
   - 飞行失事冲击仅通过座舱微幅局部材质抖动 + 仪表闪红 + 骨传导音效传达，**严禁强行翻转玩家视角**。
4. **移动与转向默认舒适配置**：
   - **转向默认**：30° / 45° 瞬转（Snap Turn），彻底消除连续旋转诱发眩晕；设置面板中同时开放可调角速度的平滑转向（Smooth Turn）。
   - **月面移动**：低惯性平稳平移（取消起步/刹车瞬时高加速度尖峰）+ 可选 **抛物线传送辅助（Teleport Assist）**，满足极度敏感用户的无晕通关需求。
5. **坐姿 / 站姿无缝双支持（Seated & Standing Calibration）**：
   - 默认优化 **坐姿（Seated）** 完成座舱驾驶并可无缝坐姿完成 EVA（自动补偿站立眼高 `+0.42m`），同时支持 **站姿（Standing）** 实感漫步；长按重置键 1.2 秒随时重校准正前方与基准眼高。
6. **移动端渲染与延迟防晕红线**：
   - 目标帧率：PICO 4 Ultra 稳定 **72Hz / 90Hz**（绝不放任帧率跌破 60fps 导致重投影拖影）；采用 Single-Pass Stereo（Mobile Multi-View）+ 中档固定注视点渲染（FFR Medium）+ 烘焙光照贴图（Lightmass/GPU Lightmass 预烘焙月面与座舱）+ 单主定向太阳光动态阴影（CSM 2 Cascades）。
   - 所有实机帧率与运动到光子延迟（MTP）指标当前标注为 `[PENDING HEADSET TEST]`。

---

## 7. 双端输入控制矩阵（Dual-Input Control Matrix）

所有输入统一托管于 UE 5.5 **Enhanced Input System**，按上下文动态切换映射表（`IMC_GlobalUI`、`IMC_Cockpit`、`IMC_EVA`、`IMC_SpaceMailbox`），确保 **PICO OpenXR 双手柄** 与 **Windows 桌面键鼠（`-nohmd`）** 100% 功能对等、无一交互缺口。

| 交互上下文 | 功能动作（Input Action） | PICO OpenXR 左手柄 | PICO OpenXR 右手柄 | Windows 桌面键鼠（`-nohmd`） |
| :--- | :--- | :--- | :--- | :--- |
| **通用 / UI** | 视角朝向 / 准星定位 | HMD 自由头部追踪 | 右手柄激光射线指向 | 鼠标移动自由视角（中心准星） |
| **通用 / UI** | 确认 / UI 点击 / 戳按 | — | `Trigger`（食指扳机）或近场直接戳碰 | `鼠标左键` |
| **通用 / UI** | 抓握物理交互件 / 拖拽空间窗口 | `Grip`（中指侧键） | `Grip`（中指侧键） | 按住 `E` 或 `鼠标右键` 抓握拖拽 |
| **通用 / UI** | 暂停菜单 / 舒适度快捷设置 | `Menu` 键（左菜单键） | — | `Esc` |
| **通用 / UI** | 一键坐站视野重置校准 | — | 长按 `B` 键 1.2s（或系统 Recenter） | 长按 `C` 键 1.0s |
| **通用 / UI** | 专注模式（折收/展开辅窗） | 短按 `Y` 键 | — | `H` 键 |
| **座舱 Act 01–03** | 反推节流阀推拉（Throttle +/-） | 抓握左侧物理油门杆前后推拉；或左摇杆 `上/下` 辅助微调 | — | `Shift` 增加推力 / `Ctrl` 减小推力（`X` 一键熄火） |
| **座舱 Act 01–03** | 姿态控制（Pitch / Yaw） | — | 抓握右侧物理摇杆倾斜；或右摇杆控制 | `W/S` 俯仰，`A/D` 偏航 |
| **座舱 Act 01–03** | 滚转微调（Roll）与水平平移 | 左摇杆 `左/右` 水平平移（着陆微调） | `A` / `B` 辅微滚转（带角度限幅） | `Q/E` 微滚转；`方向键` 着陆水平平移 |
| **座舱 Act 01–03** | 切换辅助阻尼（SAS 稳态协助） | 短按 `X` 键 | — | `T` 键 |
| **月面 EVA Act 04** | 低重力移动 / 瞬移辅助 | 左摇杆前后左右移动（可选前推唤出传送弧线） | — | `W / A / S / D` 移动 |
| **月面 EVA Act 04** | 瞬转 / 平滑转向 | — | 右摇杆 `左/右`（默认 30° Snap Turn） | 鼠标水平移动（可选 `Q/E` 30° 步进测试） |
| **月面 EVA Act 04** | 1/6G 受控低重跃起 | — | 短按 `A` 键 | `Space`（空格键） |
| **月面 EVA Act 04** | 唤出腕部全息终端 / 钉住地图 | 抬起左手腕朝向眼睛 | 右手食指直接触碰腕表页签 | `Tab` 键切换展开/收起腕部面板，鼠标点选页签 |
| **月面 EVA Act 04** | 中继校准转盘 / 装配陀螺核心 | 抓握转盘或核心组件 | 抓握旋拧或触发校准确认 | 瞄准交互件按 `F` 交互，鼠标滚轮/`A,D` 旋转校准 |
| **太空邮箱 Act 05–06** | 装填证物 / 选立场 / 选附言 | 左手拿起证物放入扫描槽 | 射线/戳按选择立场与附言卡片 | 鼠标左键点击证物槽、立场卡与附言卡 |
| **太空邮箱 Act 05–06** | 拉下实体发射闸 / 确认终章协议 | — | 抓握发射拉闸向下拉满行程 | 对准发射闸长按 `F`（或按住左键向下拖动） |

> **桌面 `-nohmd` 专项说明**：通过命令行参数 `-nohmd` 启动 Windows 构建版本时，系统自动切换至 `PC_DesktopParity` 输入配置，启用固定中心微准星、交互高亮描边与鼠标滚动微调物理旋钮功能，确保评审及开发期无需连接头显即可完整通关全部 7 幕与 3 大结局。`[PENDING WINDOWS EXECUTION]`

---

## 8. Tripo H3.5 (`v3.5-20261108`) 英雄级核心道具与移动端管线计划

为打造区别于前身作品的标志性视觉资产，同时形成可验证的 **Vibe Lab AI 3D 生产管线证据**，本项目规划使用 **Tripo H3.5 (`v3.5-20261108`)** 生成 **3 件核心英雄级交互道具**，并执行严格的**离线减面、拆分与 PBR 重烘焙**，绝不将百万面高模直接拖入移动 VR 关卡。

### 8.1 三件英雄道具规格与性能预算表

| 道具资产名 | 叙事与玩法角色 | 关键视觉特征与可动子件拆分 | 目标面数预算（LOD0 / LOD1） | 贴图与 Draw Call 预算 |
| :--- | :--- | :--- | :--- | :--- |
| **`SM_Hero_SpaceMailbox_Terminal`**（太空邮箱终端） | Act 05–06 灵魂核心交互装置，立于前哨站通信核心舱中央 | 复古航空白与哑光炭灰金属机壳、顶部窄带激光光学发射穹顶、左侧 3 组发光证物插槽、右侧独立可动橙黑警戒条纹 **物理发射拉闸（`SM_Mailbox_Lever`）** | LOD0 `≤ 12,000` Tris / LOD1 `≤ 5,000` Tris（含拉闸子件 `≤ 1,200` Tris） | 1 套 2048×2048 PBR 贴图（Albedo、Normal、合并通道 ORM、Emissive Mask），ASTC 6×6 压缩；总计 `≤ 2` Draw Calls |
| **`SM_Hero_LunarRelay_Core`**（轨道中继稳定核心） | Act 04 三座中继塔的核心交互总成（Node Alpha / Beta / Gamma 实例化复用） | 三瓣碳纤维复合定向射频抛物面、中心磁悬浮相位环、底部工业刻度微调旋钮与状态指示灯环（故障红 → 校准琥珀 → 锁相青绿，由材质标量参数驱动） | LOD0 `≤ 8,500` Tris / LOD1 `≤ 3,500` Tris | 1 套 2048×2048 PBR（ORM 合并 + Emissive），3 座节点共享同一材质实例父类；每座 `1` Draw Call |
| **`SM_Hero_DamagedGyro_Thruster`**（受损陀螺推进器模块） | Act 04 Node Gamma 徒手拆装道具 + 证物级叙事视觉锚点 | 六角便携航空冷气喷嘴组件、外框带高温烧蚀焦痕与微裂纹、内置微型指针压力表、两侧符合 VR 抓握工学的防滑提手（分损毁态与完好替换态两套材质实例） | LOD0 `≤ 6,000` Tris / LOD1 `≤ 2,500` Tris | 1 套 1024×1024 / 2048×2048 PBR（共享骨架网格，仅换贴图/材质参数）；`1` Draw Call |

### 8.2 离线移动端 VR 资产标准化处理流水线

1. **生成阶段（Tripo H3.5 `v3.5-20261108`）**：按统一硬科幻工业航空 Prompt 规范生成原始高模 GLB/FBX 与基础 PBR 贴图，完整保存生成参数与任务 ID 供 Vibe Lab 留档。`[PENDING WINDOWS EXECUTION]`
2. **离线拓扑减面与拆分（Blender / UE Modeling Tools）**：
   - 将原始高模压降至上述三角形预算内，清除非流形边与冗余内部面。
   - 拆分交互子件（发射拉闸、校准旋钮）并校正旋转轴心（Pivot Point）对齐机械铰链中心。
   - 重展非重叠 UV 通道（Channel 0 用于 PBR，Channel 1 用于 Lightmap）。
3. **离线烘焙与通道打包（Offline PBR Baking）**：
   - 将高模倒角与螺栓表面细节烘焙至低模 Normal Map 与 Ambient Occlusion。
   - 将 `AO (R) + Roughness (G) + Metallic (B)` 合并打包为单张 `ORM` 贴图，大幅降低 Android Vulkan 纹理采样带宽。
4. **UE 5.5 移动端导入与场景整合**：
   - 禁用 Nanite（Mobile Renderer 不支持）；配置 2 级 LOD 过渡距离与简单凸包碰撞体（Simple Convex Collision，加速手柄射线/抓握物理检测）。
   - 控制全局单帧总 Draw Calls 目标 `≤ 180`、场景可视三角形总预算 `≤ 600k`（针对 PICO 4 Ultra 72/90Hz 稳帧目标）。`[PENDING HEADSET TEST]`

---

## 9. 官方 100 分评审细则对齐矩阵与准入门槛核查

### 9.1 100 分评分维度逐项映射

| 评审维度 | 分值 | FARSIDE DRIFT 核心得分设计 | 可验证展示证据 | 当前状态 |
| :--- | :---: | :--- | :--- | :--- |
| **1. 创新性（Innovation）** | **25** | 将「硬核手控登月着陆」「1/6G 月背孤寂中继修复」与充满诗意的「太空邮箱 + 地球延迟回信分支」融为一体；以异步通信光行时制造独特情感张力，完全跳脱千篇一律的太空打枪或观光展厅 | 7 幕实机闭环录屏 + 3 封动态回信与 3 大实体结局分支对比演示 | 设计与剧本就绪；实机录制 `[PENDING WINDOWS EXECUTION]` |
| **2. 视觉表现与 UI 舒适度（Visuals & UI Comfort）** | **15** | 高反差月背晨昏线硬光影 + 精修 Tripo H3.5 英雄道具 + 固定座舱参考笼 + 动态角速度渐晕 + 1/6G 弧线阻尼 + 默认瞬转 + 合规 XR 视距字号，兼顾电影质感与零晕体验 | 座舱/月面高对比实机截图 + 舒适度调节菜单演示 + 移动端帧率分析 | 规范已定；真机压测 `[PENDING HEADSET TEST]` |
| **3. 空间交互、多窗口/3D 界面与空间音频（Spatial Interaction / Multi-Window / Spatial Audio）** | **15** | 座舱 3 联可重排悬浮空间窗口 + EVA 抬手腕部全息终端 + 实体油门/摇杆/发射拉闸物理操控 + 全场景 3D 空间音频（真空外声过滤、头盔骨传导呼吸心跳、中继谐波定位） | 多窗口抓握停靠实机演示 + 腕部终端抬手唤出 + 空间音频 Cue 表与实机回放 | 交互与音频 Cue 设计就绪；实机调试 `[PENDING HEADSET TEST]` |
| **4. 功能设计与用户价值（Feature Design & User Value）** | **25** | 完整七幕玩法、3 份影响回信的探索证物、可控高危着陆与 3 秒无痛重试、原子化存档自愈、3 结局图鉴收集与二周目硬核模式、双端（VR + `-nohmd`）全兼容 | 全流程可玩 APK + Windows `-nohmd` 测试版 + 失败重试与读档恢复录像 | 规格完备；工程构建 `[PENDING WINDOWS EXECUTION]` |
| **5. 完成度与开源可扩展性（Completeness & Open-Source Extensibility）** | **10** | 清晰解耦的数据驱动架构（剧本/证物/回信外置 `StringTable`/`DataTable`）、Win64-only 插件隔离脚本、开放完整的 GitHub 文档/代码/资产清单与 Vibe Lab 管线记录 | GitHub 仓库 + Commit ID + 模块化数据表结构 + 构建说明文档 | 文档体系建设中；代码合入 `[PENDING WINDOWS EXECUTION]` |
| **6. 路演与演示（Pitch / Demo）** | **10** | 3 分钟高潮切片路演脚本（月背黑障 → 手动反推着陆 → 太空邮箱拉闸发信 → 地球升起回信），清晰呈现历史获奖差异对比与真机实测数据 | Pitch Deck + 实机录制 Demo 视频 + 透明 Diff Proof 披露页 | 待实机可玩版冻结后终稿录制 `[PENDING HEADSET TEST]` |

### 9.2 官方硬性准入门槛核查表（Hard Admission Gates）

| 准入门槛 | 工程落地方案 | 当前核查状态 |
| :--- | :--- | :--- |
| **1. 安装 / 启动 / 退出 / 恢复干净无崩溃** | 剥离 Win64-only NVIDIA 插件；绑定 PICO OS 生命周期挂起/恢复与物理 `MaxDeltaTime` 钳位 | 设计完成；APK 实机验证 `[PENDING HEADSET TEST]` |
| **2. 真实可玩的完整核心循环** | Act 01–07 全通闭环 + 失败重试 + 3 结局实机演进，双端（VR & `-nohmd`）完整可玩 | 规范完成；打包试玩 `[PENDING WINDOWS EXECUTION]` |
| **3. 连续 30 分钟运行无崩溃/卡死/数据丢失** | 子关卡流式切换 + 对象池复用 + 原子 `.tmp`/CRC/`.bak` 存档机制 + 自由巡航压力测试脚本 | 架构完成；30 分钟真机烧机 `[PENDING HEADSET TEST]` |
| **4. GitHub 仓库 + Commit ID 留痕** | 全部原创代码、数据表、配置与设计文档规范提交至比赛专用仓库 | 推进中 `[PENDING WINDOWS EXECUTION]` |
| **5. Vibe Lab 资产规范** | 3 件 Tripo H3.5 (`v3.5-20261108`) 英雄道具完整留存 Prompt、原始输出与离线减面烘焙记录 | 规格已定；生成与导入 `[PENDING WINDOWS EXECUTION]` |
| **6. 历史获奖披露与清晰差异证明** | 第 1.2 节如实披露《望宇逐月》国赛三等奖（证书号 `2025238693`，蔡智鑫第一作者）及第 2.3 节 8 维度 Diff Proof 矩阵 | **已完成合规声明与差异矩阵定义**；最终随提交材料附证书扫描件与 Git Diff 证据 |
