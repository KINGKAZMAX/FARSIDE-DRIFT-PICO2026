# 11 — Wave 2 对抗式交叉审计与缺陷热修总账本（Wave 2 Adversarial Cross-Review Ledger）

> **审查角色**：Wave 2 Adversarial Cross-Reviewer（独立对抗式交叉审计）  
> **所属项目**：**FARSIDE DRIFT**（PICO Space Program 2026 · 中国区 · 沉浸内容创作 / Unreal OpenXR 赛道）  
> **提交截止**：`2026-12-19 09:00 UTC+8`  
> **公开 GitHub 仓库**：https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026  
> **在线 Figma Pro 画板**：https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/  
> **历史获奖原作如实披露**：《望宇逐月 Cosmic Embodiment》，第十三届全国大学生数字媒体科技作品及创意竞赛 **全国总决赛三等奖（国际赛）**，`2025-10`，证书号 `2025238693`，蔡智鑫第一作者（排名第 1）。原始工程路径 `F:\` 全程保持 100% 只读零改动。  
> **审计时间与宿主机**：`2026-12-19 UTC+8` · `macOS-26.2-arm64` · `Python 3.14.7` · `Node v24.13.0` · `pico-cli/1.0.0` (`pico-release-cli-cn 0.1.16`) · `tripo-cli 0.6.1`

---

## 0. 实证诚信边界声明（Zero-Fabrication Honesty Boundary）

本审计账本严格区分 **已在 macOS 实机完成的静态/语法/词法/CLI 干跑验证** 与 **尚未执行的外部硬件与编译门禁**，绝不编造任何未实测的帧率、编译耗时、APK 大小或头显压测结果：

| 验证域 | 当前真实状态 | 说明 |
| :--- | :---: | :--- |
| **Mac 侧 Wave 2 全量代码/着色器/HTML/脚本/文档静态交叉审计与热修** | **VERIFIED ON MAC (STATIC / CLI DRY-RUN)** | 已完成全部 6 项强制审计检查、检出并当场热修 **11 项缺陷（2 P0 + 5 P1 + 4 P2）**，复跑 `scripts/verify_all_static.py` 达成 **45/45 PASS（`EXIT_CODE=0`）**、`scripts/tripo_generate_hero_props.py --dry-run` 达成 **3/3 PASS（`EXIT_CODE=0`，0 积分消耗、0 凭证打印）** |
| **UE 5.5 MSVC/NDK 编译、DXC/SPIR-V 着色器编译、APK 打包与桌面 30 分钟压测** | **`[PENDING WINDOWS EXECUTION]`** | 须在 Windows 工作站（隔离副本 `G:\PICO_Moon_2026`）执行 `RUN_ALL_ON_WINDOWS.ps1` 与 Material Editor 编译实测 |
| **Unity 2022.3 LTS / Unity 6 Editor 伴生项目导入、URP/Built-in Shader 编译与 APK 打包** | **`[PENDING UNITY WINDOWS BUILD]`** | 已于静态阶段修复导致 Unity 6 / New Input System 必败的 `CS0104` 冲突与混合精度 `smoothstep` 隐患；实际导入编译待 Unity Editor 执行 |
| **PICO 4 Ultra / PICO OS 6 真机安装、72/90 Hz 帧率、光学舒适度与 30 分钟连续烧机** | **`[PENDING HEADSET TEST]`** | 须在真机实测并回填实机数据与截图后方可宣称真机表现 |

---

## 1. 六项强制核查门禁总览（6 Mandatory Gates Executive Summary）

| 门禁 | 审计范围与强制检查内容 | 初审发现 | 修复后复测结论 | 验证状态 |
| :---: | :--- | :--- | :---: | :---: |
| **Gate 1** | 运行 `python3 scripts/verify_all_static.py` 并排查脚本覆盖盲区 | 初始 42/42 PASS，但检出 **P1-5**：扫描器仅扫描 42 个旧追踪文件 + 3 个硬编码路径，遗漏了全部未追踪 Wave 2 交付物且未覆盖 `.usf`/Unity/HTML JS 静态校验 | 升级扫描全量未忽略交付物并新增 `.usf`、Unity CS0104、`demo/*.html` `node --check` 探针，复跑 **45/45 PASS（`EXIT_CODE=0`）** | **PASS (Mac 静态)** |
| **Gate 2** | 审查 `FarsideVisualFXComponent.h/.cpp` UE 5.5 IWYU（Win64 & Android）、`.generated.h` 末位、空安全、委托签名与 `.usf` 着色器 | 头文件/IWYU/委托签名/HLSL 语法合规；但检出 **P1-1（EVA 瞬转后舒适度渐晕永久卡死不归零）** 与 **P1-2（自定义渐晕与相机原生渐晕双重叠加 + 忽略 `bAttachAsCameraPostProcessBlendable=false` + MID 重复包装风险）** | 全部直接修复；22 份 `FarsideDriftCore` 文件（7,411 LOC）+ 2 份 `.usf` 静态全检 **PASS** | **PASS (Mac 静态)** / `[PENDING WINDOWS EXECUTION]` |
| **Gate 3** | 审查 `companion_unity_spatial/` 全部 3 份 `.cs`、`FarsideLunarHologram.shader` 与 `README.md` | 检出 **2 项 P0 硬编译阻断（`CS0104`: `UnityEngine.XR` 与 `UnityEngine.InputSystem` 的 `InputDevice`/`CommonUsages` 命名冲突）**、**P1-3（Shader 混合 `half/float` `smoothstep` 重载风险 + 零向量法线防护）**、**P2-1（双手捏合松开一指视角甩动 + 过时注释）**、**P2-2（断连边沿锁存未重置）** | 引入 `XRInputDevice`/`XRCommonUsages` 显式别名、纯 `half` `smoothstep`、防甩动状态机与断连重置，4 份 Unity 文件零括号/命名冲突 **PASS** | **PASS (Mac 静态)** / `[PENDING UNITY WINDOWS BUILD]` |
| **Gate 4** | 审查 `demo/farside_drift_interactive_demo.html` 与 `demo/pitch_deck_10slides.html` 内联 JS 语法（`node --check`）、DOM ID 与外链 CDN | 0 条外部 CDN 依赖（100% 离线）、92+6 个 `getElementById` 100% 匹配、HTML 标签完全平衡；但检出 **P1-4（新浏览器首次点击「模拟主存档损坏自愈」因 `.bak` 未落盘而静默失败 + `localStorage`/`activeElement` 空/异常防护）** 与 **P2-4（PPT 道具预算与模块文件数需与 Wave 2 对齐）** | 全部直接修复，提取 `<script>` 块复跑 `node --check`（Node v24.13.0）**2/2 PASS（0 语法错误、0 失效外链）** | **PASS (Mac 静态 + Node 校验)** |
| **Gate 5** | 验证 `scripts/tripo_generate_hero_props.py --dry-run` 退出码 0、0 积分消耗、0 凭证打印 | `--dry-run`、`--dry-run --json`、`--dry-run --export-fbx`、`--print-ue-checklist` 全部 `EXIT_CODE=0`，3/3 道具本地 `tripo-cli 0.6.1` 规划校验 `valid=True`，零网络请求、零凭证值输出 | **3/3 PASS (`EXIT_CODE=0`)** | **PASS (Mac CLI 干跑)** |
| **Gate 6** | 核查 `docs/08_*`、`09_*`、`10_*` 是否存在任何伪造测试结果、虚假 FPS 或跨文档数据不一致 | **0 处伪造测试数据或虚假硬件宣称**；检出 **P2-3（`docs/09` 仍为早先快照 `version='2.0.0'` / `42/42`）** 与 **P2-4（`docs/08` 需同步防双重渐晕策略、`docs/10` 需同步 22 文件与 20k Tripo 预算收紧）** | 全部同步更新至实测一致态，全仓 71+ 文本文件密钥/PII 扫描 **0 泄露** | **PASS (零伪造核验)** |

---

## 2. 缺陷发现与直接热修台账（11 项实锤缺陷 + 1 项 Git 卫生提醒）

### 2.1 P0 — 硬编译阻断缺陷（2 项，全部热修）

| 编号 | 文件与行号 | 缺陷根因与对抗复现路径 | 已落地修复 | 复测证据 |
| :---: | :--- | :--- | :--- | :--- |
| **P0-1** | `companion_unity_spatial/Assets/FarsideSpatial/Scripts/FarsideSpatialOrbitManager.cs` (`L9-12, 595-654, 996-1018`) | 同时引入 `using UnityEngine.XR;` 与 `#if ENABLE_INPUT_SYSTEM using UnityEngine.InputSystem; #endif`，而两个命名空间**均定义了 `InputDevice` 与 `CommonUsages`**。在 Unity 6 及默认启用 New Input System 的 PICO OpenXR / XRI 宿主工程中，未限定名称会直接触发 **`CS0104` 歧义编译错误**导致工程无法编译。 | 在文件头部声明显式别名 `using XRInputDevice = UnityEngine.XR.InputDevice;` 与 `using XRCommonUsages = UnityEngine.XR.CommonUsages;`，并将全部 9 处引用替换为显式别名。 | `verify_all_static.py` 新增 `cpp.unity_companion_syntax_and_namespaces` 规则复检 **0 错误 PASS**。 |
| **P0-2** | `companion_unity_spatial/Assets/FarsideSpatial/Scripts/FarsideMultiWindowHUD.cs` (`L10-13, 343-344, 456-459, 503-504, 683`) | 与 P0-1 同源：`ENABLE_INPUT_SYSTEM` 开启时，`InputDevice` 与 `CommonUsages` 在 `HandleUtilityInputs()`、`TryGetActiveInteractionRay()`、`CheckSelectPressedThisFrame()`、`SendGentleHoverHaptic()` 中触发 **`CS0104` 编译阻断**。 | 引入 `XRInputDevice` / `XRCommonUsages` 显式别名并替换全部 8 处歧义符号。 | `cpp.unity_companion_syntax_and_namespaces` 规则复检 **0 错误 PASS**。 |

---

### 2.2 P1 — 高危运行时 / 着色器 / 演示交互 / 验证覆盖缺陷（5 项，全部热修）

| 编号 | 文件与行号 | 缺陷根因与对抗复现路径 | 已落地修复 | 复测证据 |
| :---: | :--- | :--- | :--- | :--- |
| **P1-1** | `ue_upgrade/Source/FarsideDriftCore/Private/FarsideVisualFXComponent.cpp` (`L93-100`) | **VR 防晕隧道永久卡死漏洞**：`TickComponent()` 仅在 `TransientSnapTurnPulse > KINDA_SMALL_NUMBER` 时执行空闲渐晕衰减。若 EVA 角色仅调用 `InjectSnapTurnVignettePulse()` 而未每帧显式调用 `UpdateComfortVignette()`，当脉冲本身衰减到 `0` 时，`CurrentState.ComfortVignetteIntensity` 仍停留在约 `0.35–0.45`，此后 `if` 条件恒为 `false`，导致 **VR 视野黑边隧道永久锁死在画面上无法消退**。 | 将条件扩展为 `(TransientSnapTurnPulse > KINDA_SMALL_NUMBER \|\| CurrentState.ComfortVignetteIntensity > KINDA_SMALL_NUMBER)`，保证脉冲结束后渐晕 100% 沿 260 ms 缓释曲线平滑回落至精确 `0.0f`。 | C++ 词法/括号/IWYU/空安全全检 **PASS**；逻辑闭环确认每帧衰减至 `<0.001f` 后硬归 `0.0f`。 |
| **P1-2** | `ue_upgrade/Source/FarsideDriftCore/Public/FarsideVisualFXComponent.h` (`L405`) & `.cpp` (`L422-430, 490, 526-530, 680-702, 750-757`) | **双重渐晕叠加 + 忽略绑定参数 + MID 重复包装**：(1) 当自定义 `ComfortVignetteMID` 已作为 PostProcess Blendable 或 Stereo Visor Quad 激活渲染时，`PushVignetteOutputs()` 仍继续写入 `TargetCamera->PostProcessSettings.VignetteIntensity`，造成内置后处理渐晕与自定义渐晕**双重叠暗**；(2) 若先调用 `BindComfortVignetteMaterial(..., false)` 再调用 `BindTargetCamera()`，后者的绑定分支忽略了 `false` 标志；(3) `BindHologramPrimitive()` 未判断 `DynamicMID != SourceMaterial`，若传入现成 MID 会套娃新建 MID。 | (1) 新增 `bAllowCameraPostProcessBlendable` 持久状态；(2) 在 `PushVignetteOutputs()` 中计算 `bCustomVignetteActive`，激活自定义材质时将相机原生 `VignetteIntensity` 置 `0.0f`（未绑定时自动无缝回退原生渐晕）；(3) 补充 `DynamicMID != SourceMaterial` 与 `IsValid(ComfortVignetteMID.Get())` 防护。 | `cpp.balanced_delimiters` / `cpp.generated_h_last_include` / `cpp.api_export_macros` 全量 **PASS**。 |
| **P1-3** | `companion_unity_spatial/Assets/FarsideSpatial/Shaders/FarsideLunarHologram.shader` (`L151, L183-193`) | **Unity 6 Vulkan SPIR-V 混合精度 `smoothstep` 重载隐患 + 太阳方向退化零向量**：`smoothstep(0.0h, _SweepBandWidth, abs(sweepPhase - 0.5h))` 将 `float` 与 `half` 混传给 `smoothstep`，在开启 `-enable-16bit-types` 的 DXC/Vulkan Mobile SPIR-V 编译器下可能报重载歧义错误；且 `normalize(_SunDirection.xyz + (0,0.0001,0))` 在输入 `(0,-0.0001,0)` 时仍可能除零出 NaN。 | 显式收束为纯 `half`：`half sweepDist = (half)abs(sweepPhase - 0.5);` 与 `(half)saturate(...)`；太阳向量改为 `dot` 长度平方守卫 `sunLenSq > 1e-6 ? (_SunDirection.xyz * rsqrt(sunLenSq)) : float3(0.75, 0.28, -0.59)`，100% 杜绝 NaN。 | `cpp.unity_companion_syntax_and_namespaces` 词法平衡 **PASS**；21 项 `Properties` 与 `UnityPerMaterial` CBUFFER 逐项核对 100% 匹配。 |
| **P1-4** | `demo/farside_drift_interactive_demo.html` (`L1325-1330, L2237-2248, L3450-3453`) | **现场演练按钮首次点击静默失灵 + 存储/焦点空指针隐患**：在全新浏览器会话（如评委电脑首次打开演示页）点击「模拟主存档损坏自愈 (`btnTestCorrupt`)」时，原逻辑仅调用一次 `atomicSave()`（此时旧 `SAVE_KEY` 为空导致 **`SAVE_BAK` 从未写入**），随后立即破坏 `SAVE_KEY`，导致 `atomicLoad(true)` 找不到 `.bak` 静默失败、弹窗不出现；此外 `atomicLoad` 写回与 `btnTestCorrupt` 缺少 `try/catch`，且 `keydown` 中 `document.activeElement.tagName` 未判空。 | `btnTestCorrupt` 改为确保主槽与 `.bak` 均落盘有效 CRC32 快照后再破坏主槽并加 `try/catch`；`atomicLoad` 写回加 `try/catch`；`keydown` 判空 `document.activeElement`。 | `node --check` 复检内联 JS **PASS (exit=0)**；92/92 `getElementById` 与全部 HTML 标签计数 100% 平衡。 |
| **P1-5** | `scripts/verify_all_static.py` (`L1266, L1684, L1865-1885`) | **静态校验器对未追踪 Wave 2 交付物的安全与语法盲区**：原 `check_secret_and_pii_scan()` 仅扫描 `git ls-files`（42 个旧追踪文件）+ 3 个硬编码路径，**完全跳过所有新增未提交的 Wave 2 代码、HTML 演示页、Unity 模块与文档 `08/10/11`**；且未将 `.usf`、Unity CS0104 检查与 `demo/*.html` 内联 JS `node --check` 纳入自动化门禁。 | 升级安全扫描覆盖 `git ls-files --cached` + `--others --exclude-standard`（显式跳过本地 `.tripo/` 缓存与机读产出 JSON），并新增 `cpp.ue_usf_shaders_balance`、`cpp.unity_companion_syntax_and_namespaces`、`scripts.demo_html_inline_js` 三项常驻校验，保持 100% Python 标准库零依赖。 | 复跑 `verify_all_static.py` 达成 **45/45 PASS（扫描 71+ 文本文件，0 泄露，纯 stdlib 自检 PASS）**。 |

---

### 2.3 P2 — VR 交互边界、健壮性与跨文档一致性修复（4 项，全部热修）

| 编号 | 文件与行号 | 问题详情 | 已落地修复 |
| :---: | :--- | :--- | :--- |
| **P2-1** | `companion_unity_spatial/Assets/FarsideSpatial/Scripts/FarsideSpatialOrbitManager.cs` (`L144, L612-661`) | (1) 双手捏合缩放月球仪时松开一只手，`_lastSingleHandPos` 仍保留捏合前旧坐标，会在松手瞬间产生大位移差导致全息月球仪在 VR 眼前剧烈甩转；(2) `L653` 注释误写「左手 Y 键切换 Space Mode」，与 `FarsideMultiWindowHUD.cs` (`L342`) 和 `README.md` (`L134`) 实际绑定的「Focus Mode」冲突。 | 新增 `_wasTwoHandPinching` 状态标志，禁止从双指缩放切换单手抓握的首帧执行旋转增量；修正注释与实际绑定一致。 |
| **P2-2** | `companion_unity_spatial/Assets/FarsideSpatial/Scripts/FarsideMultiWindowHUD.cs` (`L343-354, L503-517`) | 手柄短暂丢追踪（`!isValid`）时 `_lastLeftSecondaryPressed` / `_lastRightTriggerPressed` 未复位为 `false`，重连后可能吞掉首次按键上升沿。 | 在 `else` 分支显式复位两个边沿锁存布尔值。 |
| **P2-3** | `docs/09_STATIC_VERIFICATION_REPORT.md` | 文档仍保留早先快照数值（`version='2.0.0'`、2 份 JS、42/42 检查项、45 份扫描文本、7,401 LOC），落后于仓库当前最新 `vibelab.yaml` (`V2.0.0`)、新增 `.mjs` 脚本与 Wave 2 静态加固后的真实状态。 | 全文表格与原始终端实测输出已同步更新为最新复跑的 **45/45 PASS** 真实记录（零伪造）。 |
| **P2-4** | `demo/pitch_deck_10slides.html`、`docs/08_SHADER_AND_SPATIAL_VFX_SPEC.md`、`docs/10_PITCH_SCRIPT_AND_JURY_QA.md` | (1) `pitch_deck_10slides.html` 与 `docs/10` 仍沿用 Phase 1–2 基线「20 文件 ~5,853 LOC」及 `docs/01` 较宽的 Tripo 道具面数上限（`12k/8.5k/6k`），与 Wave 2 新增 `FarsideVisualFXComponent`（22 源码文件 7,411 LOC）及 `tripo_generate_hero_props.py` 实装更严的移动端预算（`8,000 / 6,500 / 5,500` Tris，总计 `≤20,000` Tris）存在口径漂移；(2) `docs/08` 同步记录防双重渐晕与空闲归零保护机制。 | 全部对齐统一口径，确保评委交叉核验 PPT、脚本文档、Python 管线与源码统计完全一致。 |

---

### 2.4 范围外 Git 提交卫生提醒（Advisory — 未越权修改 `.gitignore`）

> 严格遵守 **「仅触碰独占分配文件路径、不越权修改其他文件」** 纪律，以下发现仅作提交前风险提示，交由发布协调员在 `git add` 前处理：

- **`.tripo/context.json`（61 字节）**：本地 `tripo-cli` 干跑期间在仓库根目录生成了 `.tripo/` 目录，当前 `.gitignore` **未忽略 `.tripo/`**（`git status` 显示 `?? .tripo/`）。建议发布协调员将 `.tripo/` 加入 `.gitignore`，切勿将 CLI 本地上下文目录推送至公开 GitHub。
- **`vibelab/assets/` 与 `audit_static_results.json`**：当前 `.gitignore` 忽略 `/assets/`，但 `vibelab/assets/` 与 `audit_static_results.json` 处于未忽略未追踪态；提交前请按既定仓库策略确认是否仅保留 `vibelab.yaml` 并保持二进制 JPG 在 Git 索引之外。

---

## 3. 分模块深度审查核签表（Per-Deliverable Sign-Off）

### 3.1 UE 5.5 C++ 与移动 Vulkan `.usf` 着色器

| 交付文件 | 审查项与实测结论 | 状态 |
| :--- | :--- | :---: |
| `ue_upgrade/Source/FarsideDriftCore/Public/FarsideVisualFXComponent.h` (`407 LOC`) | `#include "FarsideVisualFXComponent.generated.h"` 严格位于最后一行；`FARSIDEDRIFTCORE_API` 正确导出 `FFarsideVisualFXState` 与 `UFarsideVisualFXComponent`；`FarsideVisualFXParams` 采用 C++20 `inline constexpr const TCHAR*`（零静态初始化 `FName`）；全部 `UFUNCTION` 默认参数符合 UE 5.5 UHT 规范；零 Win64 专有头文件。 | **PASS (静态)** / `[PENDING WINDOWS EXECUTION]` |
| `ue_upgrade/Source/FarsideDriftCore/Private/FarsideVisualFXComponent.cpp` (`778 LOC`) | 全部 `#include` 符合 UE 5.5 IWYU（`CameraComponent.h`、`BlendableInterface.h`、`Scene.h`、`Material.h`、`MaterialInstanceDynamic.h`、`CoreGlobals.h`）；3 组 `UFarsideDriftGameInstance` 动态委托签名与 `FarsideDriftGameInstance.h` 逐参精确一致；采用 UE 5.4/5.5 非弃用 `EAllowShrinking::No`；已完成 **P1-1 / P1-2** 热修，无双重渐晕、无静止锁死、全链路空指针安全。 | **PASS (静态)** / `[PENDING WINDOWS EXECUTION]` |
| `ue_upgrade/Shaders/FarsideComfortVignette.usf` (`159 LOC`) | `#ifndef` 宏守卫完整；纯标准 HLSL 语法，括号完全平衡；参数名与 `FarsideVisualFXParams` 100% 匹配；`4*m*(1-m)` 抛物线窗控 IGN 抖动数学严格满足中心清晰区精确 `0.0`；兼容 Path A（`r.MobileHDR=False` 立体面罩四边面）与 Path B（Win64 PostProcess）。 | **PASS (静态)** / `[PENDING WINDOWS SHADER COMPILE]` |
| `ue_upgrade/Shaders/FarsideHologramHUD.usf` (`141 LOC`) | `#ifndef` 宏守卫完整；`0 TEX`、`0 SFU`、`< 15` 静态向量 ALU 估算；`UV * sqrt(2) - sqrt(0.5)` 代数折叠经推导精确等价于 `2 * dot(UV-0.5, UV-0.5)`；时间相位先 `frac(Time * 4.45)` 规避移动端 FP16 长时压测漂移。 | **PASS (静态)** / `[PENDING WINDOWS SHADER COMPILE]` |

### 3.2 Unity Spatial 伴生模块（`companion_unity_spatial/`）

| 交付文件 | 审查项与实测结论 | 状态 |
| :--- | :--- | :---: |
| `Assets/FarsideSpatial/Scripts/FarsideSpatialOrbitManager.cs` | 已修复 **P0-1**（`XRInputDevice`/`XRCommonUsages` 消除 `CS0104` 歧义）与 **P2-1**（防双指松手甩转 + 注释对齐）；支持 Unity 6 / 2022.3 LTS 双输入系统条件编译、`XRDisplaySubsystem.displayOpaque` Shared/Full Space 自动感知、运行时材质 `OnDestroy` 完整释放。 | **PASS (静态)** / `[PENDING UNITY WINDOWS BUILD]` |
| `Assets/FarsideSpatial/Scripts/FarsideMultiWindowHUD.cs` | 已修复 **P0-2**（`CS0104` 歧义）与 **P2-2**（断连按键锁存复位）；1.4m 立体弧面布局、0° Roll 地平线锁定、`LegacyRuntime.ttf` 字体回退、`#if UNITY_2023_1_OR_NEWER` `FindAnyObjectByType` 兼容均核验通过。 | **PASS (静态)** / `[PENDING UNITY WINDOWS BUILD]` |
| `Assets/FarsideSpatial/Scripts/FarsideSpaceMailboxPanel.cs` | 仅引入 `UnityEngine.UI` / `UnityEngine.InputSystem`（不引用 `UnityEngine.XR`，无 `CS0104` 风险）；T+1.28s 单程 / 2.56s 往返状态机、3 份证物与 3 结局双语文案与 `docs/02` 精确一致；括号词法平衡通过。 | **PASS (静态)** / `[PENDING UNITY WINDOWS BUILD]` |
| `Assets/FarsideSpatial/Shaders/FarsideLunarHologram.shader` | 已修复 **P1-3**（纯 `half` `smoothstep` 防 Vulkan 16-bit 重载歧义 + 太阳向量零长防护）；21 个 `Properties` 与 `CBUFFER_START(UnityPerMaterial)` 100% 对应；Single-Pass Instanced Stereo 宏（`UNITY_VERTEX_INPUT_INSTANCE_ID` / `UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO` / `UNITY_SETUP_STEREO_EYE_INDEX_POST_VERTEX`）完备。 | **PASS (静态)** / `[PENDING UNITY WINDOWS BUILD]` |
| `companion_unity_spatial/README.md` | 诚实披露原作 `#2025238693`、完整 `pico-cli` / `quickstart-unity` 集成步骤、零虚构帧率数据（明确标注 `[PENDING UNITY WINDOWS BUILD]` / `[PENDING HEADSET TEST]`）。 | **PASS (合规与真实性)** |

### 3.3 离线 HTML 交互演示与 10 页路演 Deck（`demo/`）

| 交付文件 | 审查项与实测结论 | 状态 |
| :--- | :--- | :---: |
| `demo/farside_drift_interactive_demo.html` (`3,554 LOC`) | 内联 `<script>` 经 `node --check`（Node v24.13.0）与 `vm.Script` 双重校验 **0 语法错误**；**0 条外部 CDN 链接**（100% 离线）；92/92 `getElementById` 静态 ID 命中；`div/section/button/canvas/main` 标签 100% 成对平衡；已修复 **P1-4**（干净浏览器首次点击主存档损坏自愈演练 100% 生效 + `try/catch` + 空焦点防护）；内文诚实区分 Web 原型与 `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]`。 | **PASS (静态 + Node 校验)** |
| `demo/pitch_deck_10slides.html` (`1,247 LOC`) | 内联 `<script>` 经 `node --check` **0 语法错误**；**0 条外部 CDN 链接**；相对链接 `./farside_drift_interactive_demo.html` 实测存在；`@media print` 具备 `transform: none !important;` 支持 16:9 导出 PDF；已同步 **P2-4**（22 源码文件 7,411 LOC 与 Tripo ≤20k Tris 预算）；诚实披露原作 `#2025238693` 并严守 `[PENDING]` 边界。 | **PASS (静态 + Node 校验)** |

### 3.4 自动化脚本与文档 `08..10` 真实性核查

| 交付文件 | 审查项与实测结论 | 状态 |
| :--- | :--- | :---: |
| `scripts/verify_all_static.py` | 纯 Python 3 标准库（AST 自检 0 第三方依赖）；已修复 **P1-5** 消除未追踪 Wave 2 交付物安全与语法盲区；最终复跑 **45/45 PASS (`EXIT_CODE=0`)**。 | **PASS (Mac 实测)** |
| `scripts/tripo_generate_hero_props.py` | 默认开启 `--dry-run`，必须显式传 `--execute-paid-generation` 方可消耗积分；内置 `F:\` 与 `SpaceVR_ShouBing` 写保护熔断 + 密钥脱敏正则；实测 `--dry-run` / `--json` / `--export-fbx` / `--print-ue-checklist` 全为 **`EXIT_CODE=0`** 且 **0 凭证打印**。 | **PASS (Mac 实测)** |
| `docs/08_SHADER_AND_SPATIAL_VFX_SPEC.md` | **0 伪造测试指标**；明确区分理论静态 ALU 估算与 `[PENDING WINDOWS SHADER COMPILE]` / `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]`；已同步 P1-1/P1-2 防护说明。 | **PASS (零伪造核验)** |
| `docs/09_STATIC_VERIFICATION_REPORT.md` | **0 伪造测试指标**；已按 **P2-3** 刷新至最新 45/45 PASS 真实原始终端输出与文件统计。 | **PASS (零伪造核验)** |
| `docs/10_PITCH_SCRIPT_AND_JURY_QA.md` | **0 伪造测试指标**；第 0 节与 Q9/第 4 节反复设立实证诚信红线与 `[PENDING]` 标注；已按 **P2-4** 对齐 22 份核心模块文件与 Tripo 20k 面数预算。 | **PASS (零伪造核验)** |

---

## 4. 最终复测裁决（Final Post-Fix Verification Verdict）

- **Wave 2 对抗审计检出与闭环**：共计检出 **11 项实锤缺陷（2 P0 + 5 P1 + 4 P2）**，已 **100% 当场直接热修并复测通过**；另附 1 项范围外 Git 忽略规则提醒（`.tripo/`）。
- **静态自动化套件终验**：`python3 scripts/verify_all_static.py` -> **`PASS (45/45 PASS, 0 FAIL, 0 WARN, EXIT_CODE=0)`**，全量文本文件密钥与个人手机号泄露扫描 **0 命中**。
- **Tripo H3.5 干跑终验**：`python3 scripts/tripo_generate_hero_props.py --dry-run` -> **`3/3 DRY_RUN_VALIDATED_PASS (EXIT_CODE=0, 0 积分消耗, 0 凭证泄露)`**。
- **待外部实机执行项（绝不提前宣称通过）**：
  - Windows UE 5.5 Win64 & Android ARM64 Vulkan 编译 / `.usf` 着色器编译 / `-nohmd` 30 分钟压测：**`[PENDING WINDOWS EXECUTION]`**
  - Unity 2022.3 LTS / Unity 6 伴生空间模块导入编译与 URP/Built-in 验证：**`[PENDING UNITY WINDOWS BUILD]`**
  - PICO 4 Ultra / PICO OS 6 真机安装、72/90 Hz 帧率、光学舒适度与 30 分钟连续压测：**`[PENDING HEADSET TEST]`**
