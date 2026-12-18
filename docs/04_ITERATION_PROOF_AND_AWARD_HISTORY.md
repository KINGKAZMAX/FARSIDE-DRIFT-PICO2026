# 曾获奖作品披露与实质性迭代证明（v1.0 → v2.0）
# Prior Award Disclosure & Substantive Iteration Proof (`SpaceVR_ShouBing` → `FARSIDE DRIFT`)

> **适用规则依据**：《PICO Space Program 2026（中国区）官方参赛规则》（`pico-space-program-rules.pdf` 第 4 页“已有作品与曾获奖作品”条款）  
> **赛事官网**：https://spaceprogram-cn.picoxr.com/  
> **截止时间**：`2026-12-19 09:00 UTC+8`  
> **参赛赛道**：沉浸内容创作 · Unreal OpenXR SDK（PICO OS 6 / PICO 4 Ultra / 全空间沉浸式 VR）  
> **诚信核验声明**：本文档严格区分“已完成工程设计/文档准备”与“待 Windows / PICO 实机执行项”；所有尚未在 Windows 主机或 PICO 真机生成的 Commit ID、SHA-256 校验和、压测数据与对比截图均明确标注为 `[PENDING WINDOWS EXECUTION]` 或 `[PENDING HEADSET TEST]`，绝不伪造任何实测结果。

---

## 1. 合规声明与诚信承诺 / Official Compliance Declaration

1. **如实披露原则**：本项目（**FARSIDE DRIFT**，v2.0）在场景基础环境资产层面继承了团队第一作者历史毕业设计及获奖原型《望宇逐月 Cosmic Embodiment》（`SpaceVR_ShouBing` / `MOON GAZING`，v1.0）的部分 Unreal Engine 5.5 静态场景与模型包。我们特此主动、完整、透明地披露该历史获奖记录与资产边界。
2. **实质性创新重构原则**：本次参赛并非“旧工程换皮”或“直接打包提交”，而是在**独立隔离的工作副本**（`G:\PICO_Moon_2026`）中围绕 PICO OS 6 / PICO 4 Ultra 全空间沉浸式 VR 进行了架构级、玩法级、交互级与工程稳定性的全面重构（从无核心闭环的 Win64 静态展示原型升级为包含 C++ `FarsideDriftCore` 模块、七幕可玩闭环、太空邮箱三结局叙事、多窗口实体化空间 HUD、VR 防眩晕系统、原子存档/重试及 Android ARM64 Vulkan 目标隔离的完整作品）。
3. **原始工程只读保护原则**：位于 `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject` 的原始获奖工程**保持绝对只读、绝不修改**，以便评审方随时进行 v1.0 与 v2.0 的文件级与运行级对比查验。
4. **原创与版权边界声明**：本项目美学方向仅在孤寂轨道氛围与硬核工业座舱光照层面参考科幻写实语言，**未复制任何受版权保护的影视 IP 角色、剧情、台词、音频或视觉素材**；所有剧本、空间交互 UI、音频设计及 Tripo H3.5 新增道具均为本次参赛全新原创制作。

---

## 2. 曾获奖作品完整信息披露 / Prior Awarded Work Registry

| 披露字段 / Field | 核实信息 / Verified Record |
| :--- | :--- |
| **原作品名称** | 《望宇逐月 Cosmic Embodiment》（工程内部代号：`SpaceVR_ShouBing` / `MOON GAZING`） |
| **获奖赛事名称** | 第十三届全国大学生数字媒体科技作品及创意竞赛（国际赛） |
| **获奖等级** | **全国总决赛三等奖（国际赛）** |
| **获奖时间** | `2025-10`（2025 年 10 月） |
| **官方证书编号** | **`2025238693`** |
| **参赛者与作者排序** | **蔡智鑫（第一作者，排名第 1）** |
| **原始工程定位（v1.0）** | 2025 毕业设计展 / PC 端 Win64 静态月球基地展示与自由飞行漫游原型（依赖 NVIDIA DLSS/Streamline） |
| **原始工程 Windows 只读路径** | `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject` |
| **引擎版本与路径** | Unreal Engine 5.5（`D:\Program Files\Epic Games\UE_5.5`） |
| **本次参赛隔离工作副本路径** | `G:\PICO_Moon_2026`（严禁改动 `F:\` 原工程） |
| **本次参赛作品名称（v2.0）** | **`FARSIDE DRIFT`** |
| **证书扫描件留档状态** | `[PENDING ARCHIVE ATTACHMENT — 提交评审材料时附证书号 2025238693 扫描件]` |

---

## 3. 原工程资产继承审计（基于 `Manifest_UFSFiles_Win64.txt` 核实）/ Asset Inheritance Audit

以下原始资产清单经由原始工程构建清单 `Manifest_UFSFiles_Win64.txt` 逐项核实，并清晰界定每一项在 v2.0 中的处置方式（**静态环境精选复用** / **玩法逻辑彻底重写** / **平台不兼容插件隔离移除**）：

### 3.1 历史地图与资产包处置明细

| 原工程内容目录 / 地图 | `Manifest_UFSFiles_Win64.txt` 核实规模与关键资产 | v1.0 用途 | v2.0（FARSIDE DRIFT）处置与重构方式 |
| :--- | :--- | :--- | :--- |
| `SCI_FI_Moon_Base/Maps/SpaceVR.umap` | 原始主展示关卡 | 静态展览入口与自由观览 | 作为环境地形/基地几何参考基底；在独立副本重构任务导演、光照、着陆区与 7 幕触发流 |
| `Brushify/Maps/Moon/Moon.umap` | 月面地貌关卡 | 月球表面展示场景 | 用于月背高反差地形视觉参考与移动 Vulkan 材质/LOD 降载优化 |
| `missiontominerva` | 1,501 个资产文件 | 科幻设施静态装饰 | **静态环境精选复用**（按移动 VR DrawCall / 纹理预算裁切与合批） |
| `SCI_FI_Moon_Base` | 1,484 个资产文件；含 `BP_Lunar_Roving_Vehicle`、`BP_Rover_Moon`、`BP_Mining_Station`、`BP_Power_Generator`、`BP_Oxygen_Station_Wall`、`BP_Station_01`、`BP_Sliding_Door*`、`BP_Outdoor_Floodlight_01` | 展览用静态基地与基础蓝图道具 | **视觉模型复用 + 交互逻辑全面接入 `FarsideDriftCore`**：将供氧站、发电站、矿站、滑动门与月球车重构为 1/6G EVA 生存补给、任务证据采集与中继修复交互节点 |
| `Brushify` | 517 个资产文件 | PC 端月面景观材质 | 仅保留必要月面景观层，适配 Android Vulkan 移动渲染管线 |
| `SpaceStation` | 463 个资产文件 | 轨道空间站环境模型 | 适配用于 Act 1–2 近月轨道与座舱外景参照 |
| `DynamicFlight` | 140 个资产文件 | 基础飞行插件/模板 | 仅作参考，核心 6-DoF 惯性漂流与手动反推着陆由全新 C++ 飞行控制逻辑主导 |
| `Astronauts_Pack` | 105 个资产文件 | 宇航员外观模型 | 用于头盔/手部及前哨宇航员视觉呈现，适配第一人称 VR 舒适度与手部交互 |
| `FirstPerson` | `BP_FirstPersonCharacter`、`BP_FirstPersonCharacter_fly` | Win64 展览漫游角色 | **彻底替换/重构**：升级为 OpenXR 6-DoF VR + `-nohmd` 桌面双模操控体系，引入 1/6G 低重力物理、防眩晕渐晕与腕部 HUD |
| `Earth` / `8k_stars_milky_way` | 地球与星空天球资源 | 太空背景天空盒 | 接入 Act 2 月背掩星逻辑（飞船切入月背时地球被月球地平线遮挡并同步触发无线电静默） |
| `VRTemplate` | UE 默认 VR 模板基础资产 | 基础 VR 脚手架 | 替换为面向 PICO OpenXR / PICO OS 6 的多窗口实体化空间交互与舒适度框架 |

### 3.2 原工程致命构建陷阱：Win64 专属 NVIDIA 插件隔离

经查验原工程 `SpaceVR.uproject`，v1.0 启用了以下 **7 个仅支持 Win64 平台的 NVIDIA 插件**：
1. `DLSS`
2. `NIS`
3. `StreamlineCore`
4. `StreamlineDLSSG`
5. `StreamlineDeepDVC`
6. `StreamlineReflex`
7. `DLSSMoviePipelineSupport`

**问题本质**：上述插件不包含 Android ARM64 二进制与 Vulkan 移动后端；直接对原工程执行 Android 打包会在编译或 Packaging 阶段中断失败。  
**v2.0 工程解决策略（在 `G:\PICO_Moon_2026` 独立副本实施）**：
- 通过 `.uproject` 插件白名单（`SupportedTargetPlatforms: ["Win64"]`）或在参赛副本配置中对 Android 目标完全屏蔽上述 7 个 Win64 插件；
- 配置独立的 Android ARM64 Vulkan 渲染参数与 ASTC 纹理压缩管线，实现 **Win64 编辑器/桌面 `-nohmd` 验证** 与 **PICO Android ARM64 Vulkan 真机打包** 的双目标无冲突构建。

### 3.3 本次参赛全新原创核心增量（Net-New v2.0 Deliverables）
- **自研 C++ 核心模块 `FarsideDriftCore`**：封装 7 幕任务导演、6-DoF 轨道惯性漂流与手动着陆、1/6G EVA 生命维持、月背无线电静默与太空邮箱延迟回信路由、三结局判定、VR 防眩晕控制、原子存档/重试、30 分钟连续运行观测子系统。
- **全新标志性交互系统“太空邮箱（Space Mailbox）”**：完整的月背证据收集、信件组合、中继窗口定时发送与跨地月延迟回信闭环。
- **多窗口实体化空间 UI（Multi-Window Diegetic Spatial HUD）**：座舱多面板遥测窗、轨道姿态辅助窗、EVA 腕部生存面板与太空邮箱空间终端。
- **Tripo H3.5 原创新 3D 道具**：为 FARSIDE DRIFT 剧情专属制作的太空邮箱发信终端核心组件、月背中继信标修复单元及证据采样舱等原创道具资产（经移动 VR 面数与材质优化接入）。

---

## 4. v1.0 vs v2.0 实质性迭代全维对比矩阵 / Side-by-Side Comparison Matrix

| 对比维度 / Dimension | 原获奖作品 v1.0（《望宇逐月 Cosmic Embodiment》 / `SpaceVR_ShouBing`） | 本次参赛作品 v2.0（**FARSIDE DRIFT**） | 实质性升级与评审价值 / Substantive Delta |
| :--- | :--- | :--- | :--- |
| **1. 目标硬件与渲染管线** | 仅面向 Win64 PC 端展示；绑定 NVIDIA DLSS / NIS / Streamline 插件 | 面向 **PICO OS 6 / PICO 4 Ultra 全空间沉浸式 VR**（OpenXR + Android ARM64 Vulkan）+ Windows `-nohmd` 桌面验证双目标 | 彻底打通移动一体机 VR 渲染与打包链路，消除 Win64 专有插件锁死问题 |
| **2. 核心玩法闭环** | 静态毕业展场景漫游与自由飞行原型，无完整目标驱动与胜负循环 | **完整 7 幕可游玩主循环**：轨道驾驶 → 惯性漂流 → 月背静默 → 手动制动着陆 → 1/6G EVA 修信标 → 太空邮箱发信 → 地球延迟回信三结局 | 从“可观览场景”跃迁为“有明确挑战、情感弧线与可复玩性的完整游戏体验” |
| **3. 航天驾驶与物理模拟** | 使用 `BP_FirstPersonCharacter_fly` 基础漫游飞行，缺乏真实着陆挑战 | 第一人称实体化座舱驾驶、6-DoF 轨道惯性漂流、反推制动着陆与着陆冲击/燃料约束 | 显著提升航天操作手感与临场紧张感 |
| **4. 1/6G 月表 EVA 与基地联动** | 基地建筑（矿站、供氧站、发电站、月球车）主要作静态景观摆放 | 1/6G 低重力 EVA 物理、氧气/电量/热控生存压力，现有基地蓝图转化为可交互补给与修复节点 | 盘活并深度重构历史场景资源，赋予每个空间地标真实功能价值 |
| **5. 标志性机制：太空邮箱** | **无此机制** | **全新增核心亮点“太空邮箱（Space Mailbox）”**：修复中继后在有限窗口投递月背证据与求救信，等待跨地月延迟回信 | 构建极具辨识度的“孤独通信”空间叙事核心，直接服务 25 分创新性评分 |
| **6. 叙事分支与复玩价值** | 单一开放展示，无分支结局与复玩激励 | **三大动态结局**：`Return Burn`（返航点火）/ `Stay at Outpost`（留守月背前哨）/ `Emergency Drift Rescue`（紧急漂流救援） | 玩家行为、证据组合与资源管理真实改变结局，提升复玩深度 |
| **7. 空间交互与多窗口 UI** | 传统基础 HUD / 展览引导，缺少多窗口空间化交互 | **多面板实体化空间 HUD**：座舱主/辅遥测窗、轨道态势窗、EVA 腕部面板、太空邮箱交互终端，支持 6-DoF 射线与手部交互 | 精准响应 PICO 空间计算“多窗口 + 3D 空间交互”15 分评审维度 |
| **8. 3D 空间音频设计** | 基础立体声环境音效 | 分层 3D 空间音频：座舱金属共振、掩星无线电静噪衰减、头盔内呼吸声与月面真空外部隔绝 | 强化沉浸感与心理张力，提供非视觉态势感知线索 |
| **9. VR 舒适度与防眩晕工程** | 未做系统性移动 VR 防眩晕工程 | 动态速度/角速度舒适度渐晕（Comfort Vignette）、座舱参考框架稳像、分段转向（Snap Turn）与平滑转向自由切换 | 专门针对 6-DoF 太空飞行与 1/6G 跳跃场景降低晕动症风险 |
| **10. 代码架构与开源可扩展性** | 以关卡蓝图组装为主，缺少模块化 C++ 架构与开发文档 | 新增独立 C++ 模块 **`FarsideDriftCore`**，数据驱动任务/信件/结局接口 + 双语开源文档 + 清晰脚本体系 | 满足 10 分完整度与开源可扩展性加分项，方便社区二次扩展 |
| **11. 失败恢复与原子存档** | 无失败重试机制、无崩溃安全存档系统 | 完整失败状态检测与检查点即时重试；临时文件+校验+原子替换存档机制 | 满足退后台恢复、异常断电不丢档、零脏状态重试等工业级要求 |
| **12. 30 分钟连续稳定性验证** | 无长时稳定性压测工具 | 内置 **30 分钟连续压测（Soak Verification）观测子系统**，自动记录运行状态与资源趋势 | 直接服务官方“30 分钟无崩溃、无卡死、无数据丢失”硬性准入门槛 |
| **13. 桌面无头显验证能力** | 缺乏标准化键鼠回归测试流程 | 完整 **`-nohmd` Windows 桌面键鼠模式**，与 OpenXR 共享 Enhanced Input 动作层 | 支持在没有头显的 CI/开发环境下快速完成 7 幕功能回归验证 |
| **14. 原创 3D 道具与美术基调** | 市场资产直接拼装，未形成统一叙事道具语言 | 新增 **Tripo H3.5 原创 3D 道具**（太空邮箱核心模组、中继信标部件、证据采样箱）+ 月背高反差冷硬光照重构 | 确立统一且原创的科幻纪实美术辨识度 |

---

## 5. 构建溯源、代码差异与哈希校验记录 / Build Provenance & Cryptographic Evidence

> **填写说明**：本节所有哈希、Commit ID 与构建指标必须在 Windows 主机（`G:\PICO_Moon_2026`）与 PICO 4 Ultra 真机实际执行完成后如实回填；**执行前严禁臆造或预填数值**。

### 5.1 Git 仓库与提交锁定信息

| 溯源字段 / Provenance Field | 当前记录 / Current Value | 状态 / Status |
| :--- | :--- | :--- |
| GitHub 公开仓库地址 | `https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026` | `VERIFIED (PUBLIC)` |
| 默认分支名 | `main` | `CONFIGURED` |
| 最终参赛提交 Commit ID（40 位 SHA-1） | `<TBD_FINAL_SUBMISSION_COMMIT_ID>` | `[PENDING GIT PUSH]` |
| 代码增量统计（`git diff --stat` / 新增 C++ 与脚本行数） | `<TBD_AFTER_FINAL_COMMIT>` | `[PENDING WINDOWS EXECUTION]` |

### 5.2 工程与安装包 SHA-256 校验和登记表

| 产物标识 / Artifact | 路径 / Path | 文件大小 | SHA-256 校验和 | 状态 / Status |
| :--- | :--- | :--- | :--- | :--- |
| 原获奖工程基线（只读） | `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject` | `<TBD>` | `<TBD_ORIGINAL_UPROJECT_SHA256>` | `[PENDING WINDOWS EXECUTION]` |
| 参赛隔离副本工程文件 | `G:\PICO_Moon_2026\SpaceVR.uproject` | `<TBD>` | `<TBD_COMPETITION_UPROJECT_SHA256>` | `[PENDING WINDOWS EXECUTION]` |
| Windows `-nohmd` 验证构建产物 | `G:\PICO_Moon_2026\Dist\Windows\...` | `<TBD>` | `<TBD_WIN64_BUILD_SHA256>` | `[PENDING WINDOWS EXECUTION]` |
| PICO Android ARM64 Vulkan APK | `G:\PICO_Moon_2026\Dist\Android_ASTC\FarsideDrift-arm64.apk` | `<TBD>` | `<TBD_ANDROID_APK_SHA256>` | `[PENDING WINDOWS EXECUTION]` |

### 5.3 30 分钟连续运行压测与真机验证记录位

| 验证项 / Verification Gate | 目标设备 / 环境 | 实测时长 / 结果 | 日志文件归档路径 | 状态 / Status |
| :--- | :--- | :--- | :--- | :--- |
| Windows `-nohmd` 7 幕全流程 & 3 结局验证 | Windows 10/11 + UE 5.5 | `<TBD>` | `<TBD_WIN_PLAYTEST_LOG>` | `[PENDING WINDOWS EXECUTION]` |
| Android ARM64 Vulkan 零报错打包验证 | Windows UAT + NDK | `<TBD>` | `<TBD_UAT_ANDROID_LOG>` | `[PENDING WINDOWS EXECUTION]` |
| PICO 4 Ultra 安装/启动/退后台恢复/退出测试 | PICO 4 Ultra / PICO OS 6 | `<TBD>` | `<TBD_ADB_LIFECYCLE_LOG>` | `[PENDING HEADSET TEST]` |
| 30 分钟连续运行稳定性压测（无崩溃/无卡死/无丢档） | PICO 4 Ultra / PICO OS 6 | `<TBD>` | `<TBD_30MIN_SOAK_LOG>` | `[PENDING HEADSET TEST]` |

---

## 6. 迭代前后实机画面对比图位 / Before & After Visual Diff Gallery

> 以下 5 组对比图位将在 Windows `-nohmd` 构建与 PICO 4 Ultra 真机运行完成后按规范截图替换，并同步归档至本仓库或评审演示文档中。

| 对比组别 / Pair | v1.0 基线画面（《望宇逐月》`SpaceVR_ShouBing`） | v2.0 参赛实机画面（**FARSIDE DRIFT**） | 验证要点 / What to Show | 状态 / Status |
| :--- | :--- | :--- | :--- | :--- |
| **Pair 1：入口与座舱视角** | `[PENDING WINDOWS EXECUTION: 截取原 F:\ 工程 SpaceVR.umap 启动视角]` | `[PENDING WINDOWS EXECUTION: 截取 v2.0 第一人称座舱 + 多面板空间 HUD + 轨道地球/月球视野]` | 展示实体化座舱、多窗口遥测 HUD 与高反差光照升级 | `[PENDING WINDOWS EXECUTION]` |
| **Pair 2：月面探索与 1/6G EVA** | `[PENDING WINDOWS EXECUTION: 截取原工程自由漫游月面基地画面]` | `[PENDING WINDOWS EXECUTION: 截取 v2.0 1/6G EVA 腕部空间面板 + 中继信标修复现场]` | 展示基地建筑从静态景观变为功能化生存/维修节点 | `[PENDING WINDOWS EXECUTION]` |
| **Pair 3：核心机制“太空邮箱”** | *v1.0 无此功能（N/A）* | `[PENDING WINDOWS EXECUTION: 截取 v2.0 太空邮箱空间终端选信/发信/地球回信界面]` | 直观呈现本次参赛全新原创核心交互与叙事亮点 | `[PENDING WINDOWS EXECUTION]` |
| **Pair 4：三结局与原子存档/重试** | *v1.0 无此功能（N/A）* | `[PENDING WINDOWS EXECUTION: 截取失败检查点重试、存档读档提示及三结局结算界面]` | 证明完整可玩循环、容错恢复与复玩价值 | `[PENDING WINDOWS EXECUTION]` |
| **Pair 5：PICO 真机运行与 30 分钟压测** | *v1.0 仅限 Win64，无法运行于 PICO 一体机* | `[PENDING HEADSET TEST: 截取 PICO 4 Ultra 实机投屏画面与 30 分钟压测通过日志摘要]` | 证明跨平台 Android Vulkan 落地与 30 分钟稳定性准入门槛达标 | `[PENDING HEADSET TEST]` |

---

## 7. 签署与复核 / Sign-Off

- **第一作者 / 项目负责人**：蔡智鑫
- **规则核对依据**：`pico-space-program-rules.pdf` 第 4 页（已有作品与曾获奖作品）
- **最终复核状态**：文档结构与历史事实披露已完成；待 Windows 构建、PICO 真机测试与 GitHub 推送完成后回填第 5–6 节实测校验证据。
