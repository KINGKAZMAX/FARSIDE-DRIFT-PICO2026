# 09 — 静态自动化校验总报告与 Tripo H3.5 干跑审计记录（Static Verification Report）

> **项目名称**：`FARSIDE DRIFT`（PICO Space Program 2026 · 中国区 · 沉浸内容创作 / Unreal OpenXR 赛道）  
> **提交截止时间**：`2026-12-19 09:00 UTC+8`  
> **公开 GitHub 仓库**：https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026  
> **团队 Figma Pro 画板**：https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/  
> **历史获奖原作如实披露**：《望宇逐月 Cosmic Embodiment》，第十三届全国大学生数字媒体科技作品及创意竞赛 全国总决赛三等奖（国际赛），`2025-10`，证书号 `2025238693`，蔡智鑫第一作者（排名第 1）。  
> **校验环境**：`macOS-26.2-arm64-arm-64bit-Mach-O` · `Python 3.14.7`（零第三方 Python 依赖）· `Node v24.13.0` · `pico-cli/1.0.0` (`pico-release-cli-cn 0.1.16`) · `tripo-cli 0.6.1`  
> **机读 JSON 产出**：`audit_static_results.json`（与下述终端实测输出同源）

> **严格诚信边界声明（ZERO FABRICATED METRICS）**  
> 本报告仅收录在 macOS 宿主环境真实运行静态校验脚本与本地 CLI 干跑（zero-credit dry-run）获得的 **100% 原始实测输出**。  
> - **已于 Mac 侧实测通过**：`vibelab.yaml` 全量 Schema 校验、14 份 Vibe Lab 视觉资产格式/像素/体积/SHA-256 校验、UE 5.5 C++/C# 静态合规与括号平衡审计、Python/JS/PowerShell 脚本静态语法与 `F:\` 只读保护审计、`.gitignore` 索引规则实测、密钥与手机号泄露扫描，以及 Tripo H3.5 (`v3.5-20261108`) 三件英雄道具本地干跑计划校验。  
> - **尚未执行的非静态环节（绝不虚报）**：Windows UE 5.5 MSVC/NDK 编译、Android ARM64 Vulkan APK 打包、桌面 `-nohmd` 实机运行与 30 分钟连续压测均标记为 **`[PENDING WINDOWS EXECUTION]`**；PICO 4 Ultra 安装/启动/切后台恢复/退出与 30 分钟真机稳定性、真机帧率表现均标记为 **`[PENDING HEADSET TEST]`**。

---

## 1. 静态验证总览表（Executive Audit Matrix）

| 模块编号 | 审计模块 | 校验工具 / 引擎 | 通过项 / 总项数 | 失败项 | 结论 |
| :---: | :--- | :--- | :---: | :---: | :---: |
| **1/6** | `vibelab.yaml` Schema、长度上限、官方强制前缀与 PICO CLI 就绪度 | 零依赖 Python Stdlib YAML 解析器 + `pico-cli` | **13 / 13** | 0 | **PASS** |
| **2/6** | Vibe Lab 7 项视觉资产（`assets/` 与 `vibelab/assets/` 双目录） | `sips` + JPEG SOI 魔数 + `hashlib.sha256` | **15 / 15** | 0 | **PASS（格式与一致性）** |
| **3/6** | UE 5.5 C++ / C# 核心模块、`.usf` 着色器与 Unity 伴生空间模块 | C/C++/C#/HLSL 词法括号审计 + UHT 宏/头文件/CS0104 规则扫描 | **7 / 7** | 0 | **PASS（静态）** |
| **4/6** | 全仓库自动化脚本（Python / JS / PowerShell）与双 HTML 演示页内联 JS | `py_compile` + `ast.parse` + `node --check` + PS1 词法/`F:\` 只读审计 | **6 / 6** | 0 | **PASS（静态）** |
| **5/6** | `.gitignore` 规则强制执行与 Git 索引洁净度 | `git check-ignore --no-index -v` + `git ls-files` | **3 / 3** | 0 | **PASS** |
| **6/6** | 密钥、令牌、私钥与个人手机号泄露扫描（全量已追踪+未忽略 Wave 2 文件） | 13 条正则安全规则（零值回显） | **1 / 1** | 0 | **PASS（0 泄露）** |
| **合计** | **`scripts/verify_all_static.py` 全量套件** | **退出码 `EXIT_CODE=0`**（产出 `audit_static_results.json`） | **45 / 45** | **0** | **100% PASS** |
| **附加** | **`scripts/tripo_generate_hero_props.py` 干跑计划校验** | `tripo` CLI `0.6.1` (`--model v3.5-20261108 --dry-run --json`) | **3 / 3** | **0** | **PASS（0 积分消耗）** |

---

## 2. 分项实测审计明细表（Detailed Audit Tables）

### 2.1 `vibelab.yaml` Schema 与 PICO CLI 工具链核查（13/13 PASS）

| 检查项 ID | 校验规则 | 实测结果 | 状态 |
| :--- | :--- | :--- | :---: |
| `vibelab.parse` | 纯 Python 标准库 YAML 解析（无 `PyYAML` 依赖） | 成功解析顶层节 `['app', 'build', 'version']`（`3,171` 字节） | **PASS** |
| `vibelab.sections` | 必需顶层节 `app`、`version`、`build` 完备 | 全部 3 节均存在 | **PASS** |
| `vibelab.app.name` | `1 <= len(name) <= 50` | `'FARSIDE DRIFT'`（`13 / 50` 字符） | **PASS** |
| `vibelab.app.slogan` | `1 <= len(slogan) <= 80` | `32 / 80` 字符 | **PASS** |
| `vibelab.app.description` | `1 <= len(description) <= 1000` 且首字符严格等于 `【PICO Space Program 参赛作品】` | `430 / 1000` 字符，`exact_prefix=True` | **PASS** |
| `vibelab.app.tags` | 精确 1 个官方服务端合法标签 Key | `['vibelab_server_vibe_app_tag_role_playing']` | **PASS** |
| `vibelab.app.category` | 枚举值属于 `{'game', 'application'}` | `'game'` | **PASS** |
| `vibelab.app.asset_refs` | `icon`、`landscape`、`detail_images`（1–7 张）、`videos`（0–3）存在且合法 | `icon=assets/icon_1024x1024.jpg`，`landscape=assets/poster_wide_2560x1440.jpg`，`detail_images=4`，`videos=0` | **PASS** |
| `vibelab.version` | `name<=50`、`notes<=1000`、`review_notes<=1000` | `version='V2.0.0'` (`6/50`)，`notes=250/1000`，`review_notes=331/1000` | **PASS** |
| `vibelab.build.repo` | GitHub URL 正则匹配、公开可见性、`commit_sha` 可选回退 `HEAD` | `https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026`，`public`，`<omitted -> git HEAD>` | **PASS** |
| `vibelab.build.toolchain` | `tech_stack`、`ai_tool<=20`、`ai_model` 非空、`teammates` 0–3 唯一 | `tech_stack='ue'`，`ai_tool='Antigravity'`，`ai_model='Gemini 4 Neon'`，`teammates=[]` | **PASS** |
| `vibelab.build.features` | 非空合法特性 Key 且无 `none` 冲突 | `['controller_support']` | **PASS** |
| `vibelab.pico_cli_readiness` | 只读检测 `pico-cli` 与 CN 区 `pico-release` 就绪态 | `pico-cli/1.0.0 (public) darwin-arm64 node-v24.13.0`，`region=cn`，`pico-release=0.1.16`，`ready=True` | **PASS** |

### 2.2 Vibe Lab 7 项视觉资产规格与双目录 SHA-256 一致性（15/15 PASS）

> 注：下表 7 项资产在 `assets/` 与 `vibelab/assets/` 双目录经 `sips` 实测格式、像素与体积上限 **100% 合规** 且 SHA-256 逐字节一致。其中 `detail_01..04` 当前为高保真概念视觉预览图，**在 Vibe Lab 正式提交前须替换为 Windows UE 5.5 / PICO 4 Ultra 真实实机截图** `[PENDING WINDOWS EXECUTION / HEADSET CAPTURE]`。

| 文件名 | 实测格式 / 像素 | 规格要求 | 实测大小（字节 / MB） | 上限 | 完整 SHA-256（`assets/` = `vibelab/assets/`） | 状态 |
| :--- | :---: | :---: | :---: | :---: | :--- | :---: |
| `icon_1024x1024.jpg` | `jpeg` · `1024×1024` | `1024×1024` JPG | `186,096 B` (`0.177 MB`) | `≤ 4 MB` | `4ea29a1775994a24f0dc8e8cd972902efabea53b129916c5353c404234fb6094` | **PASS** |
| `poster_square_1024x1024.jpg` | `jpeg` · `1024×1024` | `1024×1024` JPG | `405,727 B` (`0.387 MB`) | `≤ 5 MB` | `053c73520240c6f9a527e3a4d1fedf8bae1712010a705f7e80d9ba3647ffc8f2` | **PASS** |
| `poster_wide_2560x1440.jpg` | `jpeg` · `2560×1440` | `2560×1440` JPG | `1,095,696 B` (`1.045 MB`) | `≤ 5 MB` | `3d4ca97ee771a1fc49bc0940095a9f0c3dc6a45456402b08dce3a35d977b5ece` | **PASS** |
| `detail_01_lunar_eva_2560x1440.jpg` | `jpeg` · `2560×1440` | `2560×1440` JPG | `1,311,390 B` (`1.251 MB`) | `≤ 5 MB` | `e1f7c577f3dc852d86a1bc1eb8fb675332e9c19456ad9e235afff1ddd2e27ee8` | **PASS** |
| `detail_02_space_mailbox_2560x1440.jpg` | `jpeg` · `2560×1440` | `2560×1440` JPG | `1,061,945 B` (`1.013 MB`) | `≤ 5 MB` | `8c7346ed6eda26b1caac9a4e96ff88b76bcc1fdcb8ff6436045115843a6b1131` | **PASS** |
| `detail_03_cockpit_blackout_2560x1440.jpg` | `jpeg` · `2560×1440` | `2560×1440` JPG | `1,152,636 B` (`1.099 MB`) | `≤ 5 MB` | `7ca1a56fc0e4d2ebad7b459b63248a87a94c697003ce6e0fb7ecef1b8d38e458` | **PASS** |
| `detail_04_return_burn_2560x1440.jpg` | `jpeg` · `2560×1440` | `2560×1440` JPG | `966,637 B` (`0.922 MB`) | `≤ 5 MB` | `74a2b9b66ce142bf089a6a59900961206a99b24d03a6f3d80ca78f9f7a565f19` | **PASS** |

### 2.3 UE 5.5 C++ / C# 核心模块、`.usf` 着色器与 Unity 伴生空间模块静态审计（7/7 PASS）

共检出 **22 份 `FarsideDriftCore` 源文件、7,411 行代码**（包含原有 20 份核心文件及 Wave 2 新增并经对抗审计加固的双端空间视觉反馈组件 `FarsideVisualFXComponent.h/.cpp`），以及 2 份 `.usf` HLSL 着色器与 4 份 Unity Spatial Companion `.cs`/`.shader` 文件：
- **`.generated.h` 末位包含规则**：全部 **10 份 UHT 头文件** 100% 满足 `<Stem>.generated.h` 为最后一个 `#include`。
- **`FARSIDEDRIFTCORE_API` 导出宏**：全部 **15 个导出类/结构体**（含带嵌套括号 `UCLASS(ClassGroup = (FarsideDrift), ..., meta = (BlueprintSpawnableComponent))` 的 `UFarsideVisualFXComponent`）100% 具备导出宏。
- **括号与引号词法平衡**：全部 **22 份 `.h`/`.cpp`/`.cs` 文件**、**2 份 `.usf` 着色器** 与 **4 份 Unity `.cs`/`.shader`** 100% UTF-8 合法且 `{}` / `()` / `[]` 精确配对；Unity 端确认零 `UnityEngine.XR` / `UnityEngine.InputSystem` `CS0104` 命名冲突。
- **零 Win64 专有依赖**：去注释扫描全部 **22 份文件**，零 `Windows.h`、`d3d12.h`、`d3d11.h`、`dxgi.h`、`dlss`、`streamline` 头文件或模块依赖。

| 文件路径（相对 `ue_upgrade/Source/FarsideDriftCore/`） | 行数 (LOC) | UHT `.generated.h` 末位 | 导出类型 (`FARSIDEDRIFTCORE_API`) | 括号平衡 & 零 Win64 头 |
| :--- | :---: | :---: | :--- | :---: |
| `FarsideDriftCore.Build.cs` | 56 | N/A | ModuleRules | **PASS** |
| `Public/FarsideDriftCoreModule.h` | 13 | N/A (非 UHT) | `class FFarsideDriftCoreModule` | **PASS** |
| `Public/FarsideDriftTypes.h` | 330 | **PASS** | `FFarsideMissionLogEntry`, `FFarsideTelemetrySnapshot`, `FFarsideMailboxLetter`, `FFarsideSoakSample` | **PASS** |
| `Public/FarsideCockpitPawn.h` | 274 | **PASS** | `class AFarsideCockpitPawn` | **PASS** |
| `Public/FarsideDriftGameInstance.h` | 260 | **PASS** | `class UFarsideDriftGameInstance` | **PASS** |
| `Public/FarsideDriftGameMode.h` | 98 | **PASS** | `class AFarsideDriftGameMode` | **PASS** |
| `Public/FarsideDriftSaveGame.h` | 95 | **PASS** | `class UFarsideDriftSaveGame` | **PASS** |
| `Public/FarsideEVACharacter.h` | 159 | **PASS** | `class AFarsideEVACharacter` | **PASS** |
| `Public/FarsideRelayBeacon.h` | 124 | **PASS** | `class AFarsideRelayBeacon` | **PASS** |
| `Public/FarsideSoakTestSubsystem.h` | 92 | **PASS** | `class UFarsideSoakTestSubsystem` | **PASS** |
| `Public/FarsideSpaceMailbox.h` | 126 | **PASS** | `class AFarsideSpaceMailbox` | **PASS** |
| `Public/FarsideVisualFXComponent.h` | 407 | **PASS** | `struct FFarsideVisualFXState`, `class UFarsideVisualFXComponent` | **PASS** |
| `Private/FarsideCockpitPawn.cpp` | 1,232 | N/A | Implementation | **PASS** |
| `Private/FarsideDriftCoreModule.cpp` | 31 | N/A | Implementation | **PASS** |
| `Private/FarsideDriftGameInstance.cpp` | 502 | N/A | Implementation | **PASS** |
| `Private/FarsideDriftGameMode.cpp` | 534 | N/A | Implementation | **PASS** |
| `Private/FarsideDriftSaveGame.cpp` | 77 | N/A | Implementation | **PASS** |
| `Private/FarsideEVACharacter.cpp` | 777 | N/A | Implementation | **PASS** |
| `Private/FarsideRelayBeacon.cpp` | 374 | N/A | Implementation | **PASS** |
| `Private/FarsideSoakTestSubsystem.cpp` | 543 | N/A | Implementation | **PASS** |
| `Private/FarsideSpaceMailbox.cpp` | 529 | N/A | Implementation | **PASS** |
| `Private/FarsideVisualFXComponent.cpp` | 778 | N/A | Implementation | **PASS** |

### 2.4 脚本与 HTML 演示页静态审计（Python / JS / PowerShell / HTML，6/6 PASS）

| 类别 | 已校验脚本文件 | 校验手段 | 状态 |
| :--- | :--- | :--- | :---: |
| **Python (4 份)** | `scripts/generate_figma_boards.py`、`scripts/tripo_generate_hero_props.py`、`scripts/verify_all_static.py`、`scripts/windows/02_editor_setup_farside_level.py` | UTF-8 + `ast.parse` + `py_compile`（编译至临时目录，零 `__pycache__` 污染）；`verify_all_static.py` 100% 纯 stdlib 导入自检 | **PASS** |
| **JS / MJS (4 份)** | `scripts/batch_nano3_generate.mjs`、`scripts/batch_nano3_nasa_spacex.mjs`、`scripts/batch_nano3_nasa_spacex_pack2.mjs`、`scripts/sync_to_figma_pro.mjs` | UTF-8 + `node --check` (`v24.13.0`) | **PASS** |
| **PowerShell (6 份)** | `00_inspect_rig_env.ps1`、`01_sync_and_configure_project.ps1`、`03_build_win64_and_pico_apk.ps1`、`04_run_30min_soak_test.ps1`、`05_capture_live_ue_and_terminal.ps1`、`RUN_ALL_ON_WINDOWS.ps1` | UTF-8 有效性 + 完整 PS1 词法平衡（含 `<#...#>`、`@"..."@` here-string、`$()` 子表达式、括号与引号） + 严格 `F:\` 只读与运行时安全熔断审计 | **PASS** |
| **HTML 演示内联 JS (2 份)** | `demo/farside_drift_interactive_demo.html`、`demo/pitch_deck_10slides.html` | 提取全部 `<script>` 块经 `node --check` (`v24.13.0`) 校验零语法错误 | **PASS** |

### 2.5 `.gitignore` 规则强制执行与安全/PII 扫描（4/4 PASS）

| 检查项 | 覆盖范围 | 实测结论 | 状态 |
| :--- | :--- | :--- | :---: |
| `gitignore.must_track` | `vibelab.yaml`、7 份 `scripts/windows/*`、`FarsideDriftCore.Build.cs`（共 9 项） | 全部已纳入 Git 索引且 0 项被忽略 | **PASS** |
| `gitignore.must_ignore` | `.vibelab/`、`/assets/`、`.env`、`vibelab.local.yaml`、`*.keystore`/`*.jks`/`*.pem`、`*Secret*`、`Binaries/`、`Intermediate/`、`Saved/`、`*.apk`/`*.exe`/`*.so`/`*.pak`（共 19 项探针） | 全部 19 项准确命中对应 `.gitignore` 规则 | **PASS** |
| `gitignore.clean_git_index` | 当前 Git 索引全部 42 个已追踪文件 | 0 个违规资产、本地状态、密钥或二进制文件进入索引 | **PASS** |
| `security.secret_and_pii_scan` | 71 份文本文件（42 个 Git 已追踪文件 + 全量未忽略本地 Wave 2 交付物，跳过 16 份二进制图像与本地 `.tripo/` 缓存），13 条密钥/令牌/私钥/11位手机号规则 | **0 泄露命中**（绝不输出任何凭证原文） | **PASS** |

### 2.6 Tripo H3.5 (`v3.5-20261108`) 三件英雄道具安全干跑校验（3/3 PASS）

通过 `scripts/tripo_generate_hero_props.py`（默认 `--dry-run` 开启，须显式传入 `--execute-paid-generation` 才会消费积分），直接调用本机已安装 `tripo` CLI `0.6.1` 执行 `tripo make ... --dry-run --json` 本地规划校验（**0 网络请求、0 积分消耗、0 凭证打印**）：

| 道具 ID | 中文名称 & UE 5.5 绑定目标 | 目标高度 | 减面预算 (Tris) | Tripo H3.5 流水线链 | 本地 CLI 干跑结果 |
| :--- | :--- | :---: | :---: | :--- | :---: |
| `space_mailbox_terminal` | 太空邮箱终端 → `AFarsideSpaceMailbox` | `165 cm` | `≤ 8,000` | `v3.5-20261108` (`text_to_model`) → `decimate v3.0` (`smart_uv=true, bake=true`) | **`valid=True` / PASS** |
| `lunar_relay_core` | 月背中继信标核心 → `AFarsideRelayBeacon` | `190 cm` | `≤ 6,500` | `v3.5-20261108` (`text_to_model`) → `decimate v3.0` (`smart_uv=true, bake=true`) | **`valid=True` / PASS** |
| `damaged_gyro_thruster` | 受损陀螺仪姿控反推引擎 → Act 1–4 残骸证据 | `95 cm` | `≤ 5,500` | `v3.5-20261108` (`text_to_model`) → `decimate v3.0` (`smart_uv=true, bake=true`) | **`valid=True` / PASS** |
| **合计** | **3 件 PICO 4 Ultra Mobile Vulkan 低模烘焙 PBR `.glb`** | — | **`≤ 20,000` 总面数** | 零警告、零错误，附带完整 UE 5.5 GLB/FBX 导入核对单 | **3/3 PASS (`EXIT_CODE=0`)** |

---

## 3. 100% 原始实测命令输出（Verbatim Real Command Output）

### 3.1 `python3 /Users/mekzenx2/Documents/ChatGPT/PICO比赛/scripts/verify_all_static.py` 原始输出

```text
==============================================================================
FARSIDE DRIFT — STATIC VERIFICATION SUITE (ZERO EXTERNAL PYTHON DEPENDENCIES)
==============================================================================
Timestamp (UTC) : 2026-12-18T18:28:08.694118+00:00
Repo Root       : /Users/mekzenx2/Documents/ChatGPT/PICO比赛
Git Branch/HEAD : main @ 69e435a1f80f6e9143e2507b5481368470089ad7
Host / Python   : macOS-26.2-arm64-arm-64bit-Mach-O | Python 3.14.7
JSON Artifact   : /Users/mekzenx2/Documents/ChatGPT/PICO比赛/audit_static_results.json
==============================================================================

[1/6] vibelab.yaml Schema & PICO CLI Readiness (13/13 PASS)
------------------------------------------------------------------------------
  [PASS] vibelab.parse: Parsed top-level sections: ['app', 'build', 'version']
  [PASS] vibelab.sections: All 3 required sections present
  [PASS] vibelab.app.name: name='FARSIDE DRIFT' (len=13/50)
  [PASS] vibelab.app.slogan: len=32/80
  [PASS] vibelab.app.description: len=430/1000, exact_prefix=True
  [PASS] vibelab.app.tags: tags=['vibelab_server_vibe_app_tag_role_playing']
  [PASS] vibelab.app.category: category='game'
  [PASS] vibelab.app.asset_refs: icon=assets/icon_1024x1024.jpg, landscape=assets/poster_wide_2560x1440.jpg, detail_images=4, videos=0
  [PASS] vibelab.version: version='V2.0.0' (len=6/50), notes_len=250/1000, review_notes_len=331/1000
  [PASS] vibelab.build.repo: repo_url=https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026, visibility=public, commit_sha=<omitted -> git HEAD>
  [PASS] vibelab.build.toolchain: tech_stack='ue', ai_tool='Antigravity', ai_model='Gemini 4 Neon', teammates=[]
  [PASS] vibelab.build.features: features=['controller_support']
  [PASS] vibelab.pico_cli_readiness: pico-cli=pico-cli/1.0.0 (public) darwin-arm64 node-v24.13.0, region=cn, pico-release=0.1.16, ready=True

[2/6] Vibe Lab Visual Assets (assets/ & vibelab/assets/) (15/15 PASS)
------------------------------------------------------------------------------
  [PASS] assets.assets.icon_1024x1024.jpg: format=jpeg, dim=1024x1024 (expected 1024x1024), bytes=186096 (0.177MB <= 4MB), sha256=4ea29a1775994a24...
  [PASS] assets.assets.poster_square_1024x1024.jpg: format=jpeg, dim=1024x1024 (expected 1024x1024), bytes=405727 (0.387MB <= 5MB), sha256=053c73520240c6f9...
  [PASS] assets.assets.poster_wide_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1095696 (1.045MB <= 5MB), sha256=3d4ca97ee771a1fc...
  [PASS] assets.assets.detail_01_lunar_eva_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1311390 (1.251MB <= 5MB), sha256=e1f7c577f3dc852d...
  [PASS] assets.assets.detail_02_space_mailbox_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1061945 (1.013MB <= 5MB), sha256=8c7346ed6eda26b1...
  [PASS] assets.assets.detail_03_cockpit_blackout_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1152636 (1.099MB <= 5MB), sha256=7ca1a56fc0e4d2eb...
  [PASS] assets.assets.detail_04_return_burn_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=966637 (0.922MB <= 5MB), sha256=74a2b9b66ce142bf...
  [PASS] assets.vibelab_assets.icon_1024x1024.jpg: format=jpeg, dim=1024x1024 (expected 1024x1024), bytes=186096 (0.177MB <= 4MB), sha256=4ea29a1775994a24...
  [PASS] assets.vibelab_assets.poster_square_1024x1024.jpg: format=jpeg, dim=1024x1024 (expected 1024x1024), bytes=405727 (0.387MB <= 5MB), sha256=053c73520240c6f9...
  [PASS] assets.vibelab_assets.poster_wide_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1095696 (1.045MB <= 5MB), sha256=3d4ca97ee771a1fc...
  [PASS] assets.vibelab_assets.detail_01_lunar_eva_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1311390 (1.251MB <= 5MB), sha256=e1f7c577f3dc852d...
  [PASS] assets.vibelab_assets.detail_02_space_mailbox_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1061945 (1.013MB <= 5MB), sha256=8c7346ed6eda26b1...
  [PASS] assets.vibelab_assets.detail_03_cockpit_blackout_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=1152636 (1.099MB <= 5MB), sha256=7ca1a56fc0e4d2eb...
  [PASS] assets.vibelab_assets.detail_04_return_burn_2560x1440.jpg: format=jpeg, dim=2560x1440 (expected 2560x1440), bytes=966637 (0.922MB <= 5MB), sha256=74a2b9b66ce142bf...
  [PASS] assets.mirror_sha256_parity: All 7 pairs match identically by SHA-256

[3/6] UE 5.5 C++/C# Core Module (FarsideDriftCore) (7/7 PASS)
------------------------------------------------------------------------------
  [PASS] cpp.file_inventory: Found 22 files (7411 total LOC)
  [PASS] cpp.generated_h_last_include: Checked 10 UHT headers; 0 violations
  [PASS] cpp.api_export_macros: Checked 15 exported types; 0 violations
  [PASS] cpp.balanced_delimiters: All 22 files balanced and valid UTF-8
  [PASS] cpp.zero_win64_only_headers: Scanned 22 files (comment-stripped); 0 Win64-only headers/modules
  [PASS] cpp.ue_usf_shaders_balance: Checked 2 `.usf` shaders; 0 errors
  [PASS] cpp.unity_companion_syntax_and_namespaces: Checked 4 Unity files (.cs/.shader); 0 balance or CS0104 errors

[4/6] Scripts Validation (Python / JS / PowerShell) (6/6 PASS)
------------------------------------------------------------------------------
  [PASS] scripts.python_compile: Compiled 4 Python scripts with 0 errors: ['scripts/generate_figma_boards.py', 'scripts/tripo_generate_hero_props.py', 'scripts/verify_all_static.py', 'scripts/windows/02_editor_setup_farside_level.py']
  [PASS] scripts.verify_all_static_zero_deps: Verified 100% Python stdlib imports
  [PASS] scripts.js_node_check: Checked 4 JS/MJS scripts (v24.13.0) with 0 errors: ['scripts/batch_nano3_generate.mjs', 'scripts/batch_nano3_nasa_spacex.mjs', 'scripts/batch_nano3_nasa_spacex_pack2.mjs', 'scripts/sync_to_figma_pro.mjs']
  [PASS] scripts.ps1_utf8_and_balance: Checked 6 `.ps1` scripts; 0 UTF-8 or delimiter/quote errors
  [PASS] scripts.ps1_f_drive_readonly: Audited 6 `.ps1` scripts; 0 destructive `F:\` operations and runtime guards verified
  [PASS] scripts.demo_html_inline_js: Checked 2 inline <script> blocks across 2 HTML demos (v24.13.0); 0 JS syntax errors

[5/6] .gitignore Enforcement & Clean Git Index (3/3 PASS)
------------------------------------------------------------------------------
  [PASS] gitignore.must_track: Verified 9 critical tracked paths (0 ignored)
  [PASS] gitignore.must_ignore: All 19 sensitive/binary probes matched `.gitignore` rules
  [PASS] gitignore.clean_git_index: Inspected 42 tracked Git files; 0 forbidden index entries

[6/6] Secret & PII Leak Scan (1/1 PASS)
------------------------------------------------------------------------------
  [PASS] security.secret_and_pii_scan: Scanned 71 text files (42 tracked Git files + local deliverables, 16 binary skipped) across 13 rules; 0 leaks detected

==============================================================================
OVERALL STATIC VERDICT: PASS (45/45 PASS, 0 FAIL, 0 WARN)
NOTE: Windows UE 5.5 compile/APK/soak = [PENDING WINDOWS EXECUTION];
      PICO 4 Ultra runtime/30m soak   = [PENDING HEADSET TEST].
==============================================================================
EXIT_CODE=0
```

### 3.2 `python3 /Users/mekzenx2/Documents/ChatGPT/PICO比赛/scripts/tripo_generate_hero_props.py` 原始干跑输出

```text
==============================================================================
FARSIDE DRIFT — TRIPO H3.5 HERO PROPS PIPELINE WRAPPER
==============================================================================
Execution Mode  : DRY_RUN (zero credits spent)
Tripo CLI       : found (version=0.6.1)
Model / Retopo  : v3.5-20261108 -> decimate v3.0 (smart_uv=true, bake=true)
Output Dir      : /Users/mekzenx2/Documents/ChatGPT/PICO比赛/tripo_generated_props
Auth Presence   : TRIPO_API_KEY_set=False, ~/.tripo_exists=True (values NEVER printed)
Total Tri Cap   : 20,000 tris across 3 hero props
==============================================================================

[DRY_RUN_VALIDATED_PASS] space_mailbox_terminal — Space Mailbox Outpost Terminal (太空邮箱终端)
  UE Binding   : AFarsideSpaceMailbox (Act 5-6 Interactive Terminal) -> /Game/FarsideDrift/Props/TripoH35/SM_SpaceMailboxTerminal
  Budget/Spec  : <= 8,000 tris | height ~165 cm | GLB (baked PBR)
  CLI Dry-Run  : valid=True | wire_model=v3.5-20261108 | chain=text-to-model(text_to_model) -> decimate(highpoly_to_lowpoly)

[DRY_RUN_VALIDATED_PASS] lunar_relay_core — Lunar Farside Relay Core Module (月背中继信标核心)
  UE Binding   : AFarsideRelayBeacon (Act 4-5 Three-Node Repair Sequence) -> /Game/FarsideDrift/Props/TripoH35/SM_LunarRelayCore
  Budget/Spec  : <= 6,500 tris | height ~190 cm | GLB (baked PBR)
  CLI Dry-Run  : valid=True | wire_model=v3.5-20261108 | chain=text-to-model(text_to_model) -> decimate(highpoly_to_lowpoly)

[DRY_RUN_VALIDATED_PASS] damaged_gyro_thruster — Damaged RCS Gyro Thruster Assembly (受损陀螺仪姿控反推引擎)
  UE Binding   : Act 1-4 Lunar Crash Debris & EVA Evidence Prop -> /Game/FarsideDrift/Props/TripoH35/SM_DamagedGyroThruster
  Budget/Spec  : <= 5,500 tris | height ~95 cm | GLB (baked PBR)
  CLI Dry-Run  : valid=True | wire_model=v3.5-20261108 | chain=text-to-model(text_to_model) -> decimate(highpoly_to_lowpoly)

==============================================================================
UE 5.5 + PICO 4 Ultra (Android ARM64 Vulkan) GLB / FBX Hero Prop Import Checklist
==============================================================================
[SAFETY RULE]
  * Import ONLY into the competition working copy:
      G:\PICO_Moon_2026\FarsideDrift\Content\FarsideDrift\Props\TripoH35\
  * NEVER import, copy, or modify anything under F:\ original graduation project!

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

[SAFE DRY-RUN COMPLETE] Zero network calls made, zero credits spent.
To execute paid generation on Tripo H3.5, re-run explicitly with:
  python3 scripts/tripo_generate_hero_props.py --execute-paid-generation
EXIT_CODE=0
```

---

## 4. 尚未完成的外部实机验收门槛（Pending Non-Static Gates）

以下环节必须依次在 Windows 工作站（`DESKTOP-CIOST8O`，仅操作 `G:\PICO_Moon_2026`，严禁改动 `F:\`）及 PICO 4 Ultra 实机完成，任何数据在真实执行前均保持待测状态：

| 验收门槛 | 执行脚本 / 入口 | 真实状态 |
| :--- | :--- | :---: |
| 1. Windows 环境体检与 `F:\` 只读校验 | `scripts/windows/00_inspect_rig_env.ps1` | **`[PENDING WINDOWS EXECUTION]`** |
| 2. 复制隔离工作副本 `G:\PICO_Moon_2026\FarsideDrift`、注入 C++ 与隔离 NVIDIA 插件 | `scripts/windows/01_sync_and_configure_project.ps1` | **`[PENDING WINDOWS EXECUTION]`** |
| 3. UE 5.5 关卡组装、Win64 编译与 Android ARM64 Vulkan `.apk` 打包 | `scripts/windows/03_build_win64_and_pico_apk.ps1` | **`[PENDING WINDOWS EXECUTION]`** |
| 4. Windows `-nohmd` 7 幕通关与 30 分钟连续稳定性压测 + GPU 截屏采集 | `scripts/windows/04_run_30min_soak_test.ps1` & `05_capture_live_ue_and_terminal.ps1` | **`[PENDING WINDOWS EXECUTION]`** |
| 5. PICO 4 Ultra 安装/启动/退后台恢复/退出、72/90Hz 帧率与 30 分钟真机连续运行 | `adb install -r` + PICO OS 6 真机实测 | **`[PENDING HEADSET TEST]`** |
| 6. 替换 Vibe Lab 详情截图并执行 `pico-release-cli-cn add/commit/push` 与官网提交确认 | `docs/07_MORNING_HANDOFF_RUNBOOK.md` | **`[PENDING WINDOWS EXECUTION / HEADSET CAPTURE]`** |
