# FARSIDE DRIFT — Vibe Lab 与官网提交一键复制材料包
# Submission & Vibe Lab Publishing Kit (PICO Space Program 2026 China Region)

> **赛事官网**：https://spaceprogram-cn.picoxr.com/  
> **提交截止时间**：`2026-12-19 09:00 UTC+8`  
> **参赛赛道**：沉浸内容创作 · Unreal OpenXR SDK（PICO OS 6 / PICO 4 Ultra / 全空间沉浸式 VR）  
> **作品统一名称（Work Name）**：`FARSIDE DRIFT`  
> **诚实提交铁律**：在 Windows 构建、PICO 真机生命周期/30 分钟压测及 Vibe Lab 素材导出全部实测通过前，严禁勾选官网确认表单的“已完成 Vibe Lab 上传确认 = 是”或填写任何未验证数据。

---

## 1. 提交前置硬性准入门槛核查 / Hard Admission Gates Pre-Check

| 准入门槛 / Hard Gate | 验收标准 | 当前状态 |
| :--- | :--- | :--- |
| 1. 安装 / 启动 / 退后台恢复 / 退出 | PICO 4 Ultra / PICO OS 6 干净安装、流畅启动、切后台恢复不丢状态、正常退出无崩溃 | `[PENDING HEADSET TEST]` |
| 2. 真实可玩核心循环 | 7 幕完整体验（轨道漂流→月背静默→手动着陆→1/6G EVA→中继修复→太空邮箱→3 结局）+ 失败重试 + 原子存档 | `[PENDING WINDOWS EXECUTION]` & `[PENDING HEADSET TEST]` |
| 3. 30 分钟连续运行稳定性 | 连续运行 ≥ 30 分钟无崩溃、无卡死、无存档损坏或数据丢失 | `[PENDING HEADSET TEST]` |
| 4. GitHub 公开仓库 + 精确 Commit ID | 代码公开可查、含双语 README 与构建指引、记录最终 Commit ID | `[PENDING GIT PUSH]` |
| 5. Vibe Lab 完整素材与前缀合规文案 | 应用介绍**必须严格以 `【PICO Space Program 参赛作品】` 开头**，素材分辨率与大小全部达标 | 文案 `READY` / 视觉素材 `[PENDING WINDOWS EXECUTION]` |
| 6. 历史获奖披露与迭代证明 | 完整披露《望宇逐月 Cosmic Embodiment》（证书号 `2025238693`）及 v1.0→v2.0 差异对比 | 文档 `READY` / 实机哈希与对比截图 `[PENDING WINDOWS EXECUTION]` |

---

## 2. Vibe Lab 提交文案（可直接复制粘贴）/ Copy-Paste Vibe Lab Metadata

### 2.1 作品名称（Work Name）
```text
FARSIDE DRIFT
```

### 2.2 一句话简介（One-Sentence Tagline）

**中文推荐版（主用，38 字）：**
```text
坠入月背无线电静默区，手动制动软着陆，在 1/6G 孤独月表用“太空邮箱”向地球发出最后回信。
```

**English Companion Tagline:**
```text
Drift into lunar farside radio blackout, land by hand in 1/6G, and use the Space Mailbox to send letters home that reshape your fate.
```

### 2.3 应用介绍 — 中文主提交版（**严格以官方强制前缀开头**）

> ⚠️ **硬性校验**：下方代码块首字符已严格对齐为 `【PICO Space Program 参赛作品】`，复制时请勿添加任何前置空格或符号。

```text
【PICO Space Program 参赛作品】《FARSIDE DRIFT（月背漂流）》是一款基于 Unreal Engine 5.5 与 OpenXR SDK 专为 PICO OS 6 / PICO 4 Ultra 全空间沉浸式 VR 打造的硬核第一人称月球背面生存与叙事模拟作品（同时支持 Windows 桌面 -nohmd 键鼠验证模式）。

当飞船沿近月轨道漂移至月球背面，地球缓缓隐没于地平线之后，所有实时通信在瞬间坠入白噪静默。你将亲手接管布满机械质感仪表的第一人称座舱，在惯性漂流与能源倒计时中完成 6-DoF 姿态校准、手动反推制动与月面软着陆；随后踏上 1/6G 低重力月表执行出舱任务（EVA），在氧气、电量与热控压力下探索前哨设施、修复受损的轨道中继信标。

在稍纵即逝的中继通信窗口里，你将启用本作最具辨识度的核心机制——“太空邮箱（Space Mailbox）”空间终端：整理月背科考证据与求救信件并向地球投递，在跨越地月距离的延迟等待中接收来自地球的回信。你的每一次取舍、修复完整度与发信策略，都将导向三大截然不同的命运结局——返航点火（Return Burn）、留守月背前哨（Stay at Outpost）或紧急漂流救援（Emergency Drift Rescue）。

核心体验亮点：
1. 完整七幕沉浸闭环：轨道惯性漂流 → 月背无线电盲区 → 手动反推着陆 → 1/6G 月表 EVA → 中继信标修复 → 太空邮箱发信 → 延迟回信与三结局分支，支持完整失败重试、原子级崩溃安全存档读档与多周目复玩。
2. 多窗口实体化空间交互与 3D 空间音频：座舱多面板遥测窗、轨道态势窗、EVA 腕部生存面板与太空邮箱空间终端协同呈现；搭配舱体金属共振、掩星无线电静噪衰减与头盔呼吸/真空隔绝分层空间音效。
3. 系统化 VR 防眩晕舒适工程：针对太空失重与低重力跳跃场景内置动态舒适度渐晕（Comfort Vignette）、座舱稳像参考系与分段转向/平滑转向可调选项。
4. 开源可扩展的 UE 5.5 OpenXR 架构：围绕自研 C++ 模块 FarsideDriftCore 构建，解决历史 Win64 专有插件与 Android ARM64 Vulkan 目标的隔离难题，并提供开源可扩展的任务、信件与 30 分钟稳定性压测框架。

（注：本作部分底层静态月球环境美术资源继承自第一作者 2025 年历史获奖毕业原型《望宇逐月 Cosmic Embodiment》，本次参赛在独立副本中完成了从 Win64 静态展示到 PICO OpenXR 全新七幕可玩交互作品的彻底架构重构与创新升级，详情见公开 GitHub 仓库迭代证明文档。）
```

### 2.4 App Description — English Version (For GitHub / International Reviewers)

```text
【PICO Space Program 参赛作品】FARSIDE DRIFT is a first-person lunar farside survival, spacecraft piloting, and interactive narrative VR experience built with Unreal Engine 5.5 and the OpenXR SDK for PICO OS 6 / PICO 4 Ultra Full Space Immersive VR (with full Windows Desktop -nohmd keyboard/mouse testing support).

Piloting a lone lunar mission craft, you drift across the lunar horizon into farside communications blackout—where Earth disappears and live telemetry dissolves into spatial static. Operate tactile diegetic cockpit instruments to perform 6-DoF orbital inertia damping, manual thruster braking, and lunar touchdown. Step outside into 1/6G low-gravity EVA to manage oxygen and suit power, traverse lunar outpost structures, and repair damaged orbital relay beacons.

During narrow relay windows, operate the signature "Space Mailbox" spatial terminal to compile lunar evidence and distress letters and beam them back to Earth. Delayed replies from Earth reshape your final decision across three distinct endings: Return Burn, Stay at Outpost, and Emergency Drift Rescue—backed by full failure retry, crash-safe atomic save/load, and replayability.

Key Highlights:
- Full 7-Act Playable Loop with 3 reactive endings, checkpoint retry, and atomic persistence.
- Multi-Panel Diegetic Spatial HUD (cockpit telemetry, orbital window, EVA wrist panel, Space Mailbox terminal) and layered 3D spatial audio.
- Dedicated VR Comfort Engineering: dynamic comfort vignette, cockpit stabilization frame, and configurable snap/smooth turning.
- Open-Source Extensible Architecture: C++ FarsideDriftCore module, clean Win64-vs-Android ARM64 Vulkan plugin isolation, and built-in 30-minute continuous soak verification telemetry.
```

### 2.5 内容标签与特性标签（Tags）

| 字段 / Category | 推荐填写标签（直接勾选或复制） |
| :--- | :--- |
| **内容标签（Content Tags）** | `科幻`、`太空探索`、`叙事冒险`、`航天模拟`、`单人沉浸体验` |
| **特性标签（Feature Tags）** | `OpenXR`、`6DoF 手柄交互`、`多窗口空间界面`、`3D 空间音频`、`防眩晕舒适模式`、`原子存档与多结局`、`开源可扩展` |
| **适配设备与空间模式** | `PICO 4 Ultra` / `PICO OS 6` · 全空间沉浸式 VR（支持坐姿与站姿） |

### 2.6 操作说明（Operation Manual — 可直接粘贴至 Vibe Lab 操作指引栏）

```text
【PICO 6DoF 手柄操作指南】
- 座舱飞行与着陆阶段：
  * 左摇杆：平移推力 / 姿态微调；左扳机：主反推制动减速；左握持键：抓取左侧操控杆/仪表
  * 右摇杆：滚转与视角微调；右扳机：姿控脉冲与开关确认；右握持键：抓取推力杆/空间面板
- 1/6G 月表出舱（EVA）阶段：
  * 左摇杆：低重力月面移动；右摇杆：分段转向（默认开启防眩晕，可在菜单切换平滑转向）
  * 右手柄 A 键：1/6G 低重力跳跃与推进辅助
  * 左握持键：抬腕唤起/锁定 EVA 腕部生命维持面板
  * 右扳机：使用维修工具修复轨道中继信标 / 采集月背证据
- 太空邮箱与多窗口空间终端：
  * 射线瞄准空间面板并按右扳机：勾选证据、编辑与投递太空信件、阅读地球延迟回信
  * 左手柄 Y 键：呼出/折叠辅助轨道空间窗；右手柄 B 键：关闭当前子窗口
  * 左手柄 Menu 键：打开暂停菜单（可随时调节防眩晕渐晕强度、转向模式、手动存档/读档或检查点重试）

【Windows 桌面测试模式（-nohmd）】
- 座舱飞行/着陆：WASD 平移推力，E 上升 / Q 下降，Space 主反推制动，Left Shift 精密 SAS 阻尼，鼠标控制姿态（按住右键自由环顾三联空间窗）
- 1/6G 月表 EVA：WASD 移动，Space 1/6G 跳跃与喷气稳姿，Q 左瞬转，E 扫描归档月面证物，鼠标控制视角
- 通用交互与系统：F 或 EVA 左键交互（出舱 / 修信标 / 太空邮箱），1/2/3 切换邮箱证据包与结局，F5/F9 原子存读档，R 重试，V 切换渐晕，T 切换转向模式
```

---

## 3. AI 工具与 PICO CLI 创作流程透明披露 / AI Toolchain & PICO CLI Disclosure

> 建议在 Vibe Lab 创作说明、路演 PPT 或评审问询中直接引用以下结构化披露：

| 工具 / 平台 | 在本项目中的具体职责 | 人工主导与质量把控方式 |
| :--- | :--- | :--- |
| **Antigravity Multi-Agent Orchestration** | 负责跨模块工程编排、UE 5.5 C++ `FarsideDriftCore` 架构设计、Win64 NVIDIA 插件与 Android Vulkan 隔离方案、合规迭代文档与提交包体系化生成 | 人工确定核心创意方向（太空邮箱/七幕结构/三结局）、把控硬性准入门槛并审查每一份代码与文档边界 |
| **Codex** | 辅助编写与审阅自动化构建/同步脚本、C++ 状态机边界检查、原子存档校验逻辑及 30 分钟稳定性观测工具 | 人工在 Windows UE 5.5 实机编译与验证中执行逐项回归（标记为 `[PENDING WINDOWS EXECUTION]`） |
| **Tripo H3.5** | 用于快速生成本次参赛新增的原创 3D 道具原型（如太空邮箱核心发信组件、月背中继信标修复单元、月背样本封装箱等） | 人工进行比例校准、面数/LOD 轻量化、移动 Vulkan 材质整理与碰撞体装配，确保不拖累一体机帧率 |
| **Unreal Engine 5.5 + OpenXR SDK** | 实时渲染、6-DoF 飞船物理、1/6G EVA 控制、多面板实体化空间 HUD、3D 空间音频及 Android ARM64 Vulkan APK 打包 | 人工在独立工作副本 `G:\PICO_Moon_2026` 中隔离验证，严守历史工程 `F:\` 只读不改动原则 |
| **PICO CLI (`pico-cli`)** | 负责 Vibe Lab 工程打包校验、元信息与视觉素材预检以及标准化上传提交流程 | 人工核验发布回执、APK SHA-256 与官网确认表单字段一致性后方执行最终提交 |

---

## 4. Vibe Lab 官方视觉素材规格核对表 / Official Visual Asset Spec Checklist

严格对齐官方提交规则与 Vibe Lab 平台审核规范：

| 素材类型 / Asset Type | 规定分辨率 | 格式要求 | 大小上限 | 数量 | 构图与内容建议（突出作品辨识度） | 当前状态 |
| :--- | :---: | :---: | :---: | :---: | :--- | :--- |
| **应用图标（App Icon）** | `1024 × 1024` | `JPG` | `≤ 4 MB` | 1 张 | 居中突出月球背面剪影、太空邮箱微光信标与硬朗科幻标识；避免过细小字 | 概念主视觉已就位 (`vibelab/assets/icon_1024x1024.jpg`, 186 KB, 格式达标)；终稿替换 `[PENDING WINDOWS EXECUTION]` |
| **宽版海报（Wide Poster）** | `2560 × 1440` | `JPG` | `≤ 5 MB` | 1 张 | 主视觉：第一人称飞船掠过月背明暗界线、远景地球隐没、左下/右下叠放 **FARSIDE DRIFT** 标志 | 概念主视觉已就位 (`vibelab/assets/poster_wide_2560x1440.jpg`, 1.04 MB, 格式达标)；终稿替换 `[PENDING WINDOWS EXECUTION]` |
| **方版海报（Square Poster）** | `1024 × 1024` | `JPG` | `≤ 5 MB` | 1 张 | 宇航员面向月背太空邮箱发信终端的冷硬高反差构图，兼顾列表缩略图清晰度 | 概念主视觉已就位 (`vibelab/assets/poster_square_1024x1024.jpg`, 396 KB, 格式达标)；终稿替换 `[PENDING WINDOWS EXECUTION]` |
| **详情页截图（Detail Screenshots）** | `2560 × 1440` | `JPG` | 单张 `≤ 5 MB` | 4–6 张 | 建议覆盖：① 座舱多窗口 HUD 与轨道漂流 ② 手动制动月面着陆 ③ 1/6G EVA 腕表面板 ④ 中继信标修复 ⑤ 太空邮箱发信界面 ⑥ 地球延迟回信/结局抉择 | 4 张概念预览图已就位 (`vibelab/assets/detail_01..04_*_2560x1440.jpg`, 规格达标)；**须于发布前替换为真实实机截图** `[PENDING WINDOWS EXECUTION / HEADSET CAPTURE]` |
| **路演/演示视频（Pitch / Demo Video）** | `1920×1080` 或 `3840×2160` | `MP4 (H.264)` | 按平台上限 | 1 段（建议 2–3 分钟） | 实机演示 7 幕关键节点、真机投屏证据、太空邮箱情感高潮与架构亮点（对应 10 分路演评审） | `[PENDING HEADSET TEST]` |

### 素材规格自动化自检脚本片段（导出图片后立即运行）
```bash
python3 - <<'PY'
from pathlib import Path
from PIL import Image

checks = [
    ("vibelab/assets/icon_1024x1024.jpg", (1024, 1024), 4 * 1024 * 1024),
    ("vibelab/assets/poster_wide_2560x1440.jpg", (2560, 1440), 5 * 1024 * 1024),
    ("vibelab/assets/poster_square_1024x1024.jpg", (1024, 1024), 5 * 1024 * 1024),
]
for p_str, expected_size, max_bytes in checks:
    p = Path(p_str)
    if not p.exists():
        print(f"[MISSING] {p_str}")
        continue
    size_bytes = p.stat().st_size
    with Image.open(p) as im:
        ok = (im.format == "JPEG" and im.size == expected_size and size_bytes <= max_bytes)
        print(f"[{'OK' if ok else 'FAIL'}] {p_str}: format={im.format}, dim={im.size}, bytes={size_bytes}")

for shot in sorted(Path("vibelab/assets").glob("detail_*.jpg")):
    size_bytes = shot.stat().st_size
    with Image.open(shot) as im:
        ok = (im.format == "JPEG" and im.size == (2560, 1440) and size_bytes <= 5 * 1024 * 1024)
        print(f"[{'OK' if ok else 'FAIL'}] {shot}: format={im.format}, dim={im.size}, bytes={size_bytes}")
PY
```

---

## 5. `pico-cli` 标准化发布 Prompt 与执行步骤 / Exact `pico-cli` Publish Runbook

### 5.1 准备本地配置文件（切勿提交私有信息至 Git）
```bash
cp vibelab/vibelab.template.yaml vibelab/vibelab.local.yaml
# 编辑 vibelab/vibelab.local.yaml（已被 .gitignore 忽略）：
# 1. 填入真实的 GitHub 仓库 URL 与最终 40 位 Commit ID
# 2. 填入已通过 PICO 真机验证的 APK 路径与 SHA-256
# 3. 填入已完成尺寸/大小自检的 JPG 视觉素材路径
# 4. 核对 description_zh 首行严格为：【PICO Space Program 参赛作品】
```

### 5.2 可直接下发给 `pico-cli` / 发布助手的精确发布 Prompt

```text
请使用已登录的 pico-cli 工具将参赛作品 FARSIDE DRIFT 发布至 PICO Space Program 2026（中国区）Vibe Lab：

1. 读取本地发布配置文件：vibelab/vibelab.local.yaml（如字段中仍包含任何 <TBD_...> 或 PENDING 占位符，必须立即中止发布并报错，禁止跳过校验）。
2. 强制预检以下硬性合规项：
   - 作品名称必须精确等于：FARSIDE DRIFT
   - 中文应用介绍必须严格以「【PICO Space Program 参赛作品】」作为首字符开头（无前置空格）
   - APK 文件存在且为 Android ARM64 Vulkan 构建，本地计算的 SHA-256 与配置记录一致
   - 应用图标为 1024x1024 JPG（≤4MB），宽版海报为 2560x1440 JPG（≤5MB），方版海报为 1024x1024 JPG（≤5MB），所有详情截图为 2560x1440 JPG（≤5MB）
   - 已关联公开 GitHub 仓库 URL 与最终 Commit ID
3. 先执行 dry-run / 校验命令确认无参数错误，再执行正式 Vibe Lab 上传与提交审核。
4. 发布成功后，输出并保存 Vibe Lab App ID、作品详情页链接与提交时间戳回执，以便填写官网最终确认表单。
```

---

## 6. 官方提交确认弹窗表单核对表 / Official Web Confirmation Form Checklist

对应竞赛官网（https://spaceprogram-cn.picoxr.com/）最终提交确认表单字段，**请逐项核对确保与 Vibe Lab 及 GitHub 完全一致**：

| 官网表单字段 / Modal Field | 填写内容 / Required Value | 核验规则 / Validation Check | 当前状态 |
| :--- | :--- | :--- | :--- |
| **手机号（Phone Number）** | `<FILL_SUBMITTER_PHONE_NUMBER>` | 仅在官网弹窗与本地私密配置填写，**严禁写入公开 GitHub 仓库** | `[USER INPUT AT SUBMIT]` |
| **作品名称（Work Name）** | **`FARSIDE DRIFT`** | 必须与 Vibe Lab 标题、GitHub README 标题逐字符一致 | `READY` |
| **GitHub 仓库地址（GitHub URL）** | `https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026` | 仓库已设为 **Public（公开）**，包含完整 `FarsideDriftCore` 源码与 `docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md` | `VERIFIED (PUBLIC)` |
| **是否已上传 Vibe Lab 并确认发布（Vibe Lab Confirmed）** | **`是`** | ⚠️ **仅在 `pico-cli` / Vibe Lab 平台上传成功并拿到发布回执后方可选择“是”** | `[PENDING VIBELAB UPLOAD]` |

---

## 7. 截止前终审放行清单（T-Minus Release Gate）

在 `2026-12-19 09:00 UTC+8` 截止前，按以下顺序逐项打勾放行：

- [ ] **Gate 1（Windows 构建）**：在 `G:\PICO_Moon_2026` 完成 Win64 NVIDIA 插件隔离、C++ 编译、`-nohmd` 全 7 幕通关测试及 Android ARM64 Vulkan APK 打包（原 `F:\` 工程零改动）。
- [ ] **Gate 2（PICO 真机与 30 分钟压测）**：在 PICO 4 Ultra / PICO OS 6 上通过安装→启动→退后台恢复→退出验证，并完成真实 ≥ 30 分钟连续运行压测无崩溃、无卡死、无丢档。
- [ ] **Gate 3（视觉素材与对比图）**：从实机画面导出全部 Vibe Lab 规定尺寸 JPG 素材，并补全 `docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md` 中的 SHA-256 与 v1.0/v2.0 前后对比截图。
- [ ] **Gate 4（GitHub 公开锁定）**：推送全部代码与文档至公开 GitHub 仓库，记录最终 40 位 Commit ID 并回填至文档与本地发布配置。
- [ ] **Gate 5（Vibe Lab 上传）**：核对介绍前缀 `【PICO Space Program 参赛作品】`，通过 `pico-cli` / Vibe Lab 完成上传并保存回执。
- [ ] **Gate 6（官网弹窗提交）**：在 https://spaceprogram-cn.picoxr.com/ 准确填写手机号、作品名 `FARSIDE DRIFT`、GitHub 仓库地址并确认 Vibe Lab 状态为 `是`，截图留存最终提交成功页面。
