# 06 — Phase 1 独立对抗审计报告与实锤修复记录（Adversarial Chief Reviewer Audit）

> **审计角色**：Adversarial Chief Reviewer（独立技术与赛事合规审计官）  
> **审计对象**：`/Users/mekzenx2/Documents/ChatGPT/PICO比赛` 全部 Phase 1 产物（C++ 源码、Build.cs、INI 配置、Windows PowerShell/Python 脚本、赛事文档、`.gitignore` 与 Vibe Lab 模板及视觉资产）  
> **目标赛事**：PICO Space Program 2026（中国区）· 沉浸内容创作 · Unreal OpenXR SDK（PICO OS 6 / PICO 4 Ultra）  
> **诚信标注声明**：本报告仅记录在 macOS 审查环境实际执行的逐行代码审计、静态语法/结构校验与文件级直接修复结果。所有需要 Windows UE 5.5 工具链编译、打包、`-nohmd` 实机运行及 PICO 4 Ultra 真机验证的环节均如实标注为 **`[PENDING WINDOWS EXECUTION]`** 或 **`[PENDING HEADSET TEST]`**，绝不捏造任何编译成功、FPS 曲线或头显实测结论。

---

## 1. 审计总评与范围清点（Executive Summary & Scope）

### 1.1 逐文件审计清点

| 类别 | 审计范围 | 数量 | 审计方式 |
| :--- | :--- | :---: | :--- |
| **UE 5.5 C++ 源码与构建规则** | `ue_upgrade/Source/FarsideDriftCore/` 全部 `.Build.cs`、`Public/*.h`、`Private/*.cpp` | 20 | 逐行 UE 5.5 IWYU/UHT/OpenXR/AudioMixer/Android 静态审计 + 括号/头文件顺序自动校验 |
| **Windows 自动化脚本** | `scripts/windows/00_*.ps1`、`01_*.ps1`、`02_*.py`、`03_*.ps1`、`04_*.ps1` | 5 | 逐行 PS 5.1/7 StrictMode 审计 + `py_compile` + 括号/引号/here-string 静态校验 + `F:\` 只读防护核查 |
| **UE 5.5 平台覆写 INI** | `ue_upgrade/Config/Android_OpenXR_Overrides.ini`、`Win64_OpenXR_Overrides.ini` | 2 | 逐节核对 UE 5.5 `config=Engine` / `config=Game` / `config=Input` 归属与 Vulkan/AFS 字段 |
| **赛事文档与提交套件** | `README.md`、`docs/01_*` 至 `docs/05_*`、`vibelab/vibelab.template.yaml`、`.gitignore` | 8 | 规则前缀、原工程披露、零捏造诚信核查、跨文件键位与路径一致性核对 |
| **Vibe Lab 图像资产** | `vibelab/assets/*.jpg` | 7 | 使用 `sips` 实测格式、像素分辨率与字节大小 |

### 1.2 总体审计结论

- **共发现 17 项实锤缺陷/隐患**（含 **6 项 P0 级硬阻断缺陷**、**7 项 P1 级高危运行时/压测失真/视觉交互缺陷**、**4 项 P2 级文档与资产规范偏差**），**全部 17 项已在本次审计中直接通过 `edit_file` 完成修复并通过静态复核**。
- **核心合规项通过**：
  - `docs/05_SUBMISSION_AND_VIBELAB_KIT.md` 与 `vibelab/vibelab.template.yaml` 的应用介绍均严格以 `【PICO Space Program 参赛作品】` 零前导空格开头。
  - 全部文档零伪造 FPS、零伪造压测数据、零虚假头显结论，所有未在 Windows/真机执行的验证项均准确标注 `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]`。
  - 全部 5 份 Windows 脚本均严格只读保护原 `F:\` 获奖工程（且进一步加固了 `03_build_win64_and_pico_apk.ps1` 的整盘 `F:\` 防误写熔断）。
  - `vibelab/assets/` 下 7 张 JPG 资产经 `sips` 实测全部满足 JPEG 格式、准确分辨率（`1024×1024` / `2560×1440`）与大小上限（0.18–1.25 MB），已在文档中诚实标注其为“格式合规的概念主视觉，详情截图需在发布前替换为真实实机画面”。

---

## 2. 实锤缺陷与直接修复台账（Bug & Remediation Ledger）

### 2.1 P0 级硬阻断缺陷（不修复将直接导致打包失败、操控失效、物理失控或仓库丢脚本）

| 编号 | 所在文件 | 缺陷根因（Root Cause） | 实际影响 | 已实施修复 |
| :--- | :--- | :--- | :--- | :--- |
| **P0-1** | `scripts/windows/03_build_win64_and_pico_apk.ps1`<br>`README.md` | `RunUAT.bat BuildCookRun` 参数列表（Win64 与 Android）均**遗漏 `-package` 标志**。 | UE 5.5 执行 Android `BuildCookRun` 缺少 `-package` 时会跳过 Gradle 打包步骤、**完全不生成 `.apk`**，脚本在第 455 行必然报错中止。 | 已在 `$winUatArgs`、`$andUatArgs` 及 `README.md` 打包示例命令中补齐 `"-package"`。 |
| **P0-2** | `ue_upgrade/Source/FarsideDriftCore/Public/FarsideCockpitPawn.h`<br>`Private/FarsideCockpitPawn.cpp`<br>`Public/FarsideEVACharacter.h`<br>`Private/FarsideEVACharacter.cpp` | **多别名 `BindAxisKey` 归零覆盖缺陷**：`Gamepad_LeftX`、`MotionController_Left_Thumbstick_X`、`OculusTouch_Left_Thumbstick_X` 均绑定到同一个直接赋值回调 `HandleGamepadLeftX(Value) { GamepadMoveInput.Y = Value; }`（LeftY/RightX/RightY 同理）。 | UE `UPlayerInput` 每帧会按顺序触发全部绑定轴，空闲设备的 `0.0f` 会立即覆写活跃手柄/摇杆的非零值，导致 **PICO OpenXR 摇杆与 Xbox 手柄摇杆在座舱和 EVA 下彻底失灵**。 | 改为 1 参数 `BindAxisKey(Key)` 注册 + 每帧通过 `SampleStrongestAxis()`（调用 `InputComponent->GetAxisKeyValue(Key)` 取最大绝对值）轮询；同时补充 `PICO_*` OpenXR 键名/扳机轴，并在两头文件补充 `#include "InputCoreTypes.h"` 保证严格 IWYU 编译通过。 |
| **P0-3** | `ue_upgrade/Config/Android_OpenXR_Overrides.ini`<br>`Win64_OpenXR_Overrides.ini`<br>`scripts/windows/01_sync_and_configure_project.ps1` | **INI 分类错位 + 默认开启的 `AndroidFileServer` 未真正关闭**：<br>1. `[/Script/EngineSettings.GeneralProjectSettings]`（`bStartInVR`）与 `[/Script/OpenXRHMD.OpenXRHMDSettings]`（`bIsFBFoveationEnabled`）均为 `config=Game`，写在 `*Engine.ini` 中会被 UE 5.5 **静默忽略**。<br>2. `[/Script/Engine.InputSettings]` 属于 `config=Input`，写在 `WindowsEngine.ini` 中同样被忽略。<br>3. `AndroidFileServer` 在 UE 5.5 默认启用（`EnabledByDefault: true`），原 `.uproject` 中并不存在该项，原脚本 `if ($pluginEntries.ContainsKey("AndroidFileServer"))` 为假，**从未在 `.uproject` 中显式禁用**。 | PICO 一体机可能无法自动以 Full Space VR 启动（`bStartInVR=True` 失效）、FFR 失效，且 Android Shipping 打包面临 `AndroidFileServer` 打包失败风险。 | 1. 在 `01_sync_and_configure_project.ps1` 中强制向 `.uproject` 写入 `AndroidFileServer: Enabled=false`，并补齐 `bBuildForVulkan=True` 与 `bCompileAFSProject=False`。<br>2. 自动备份并生成/合并 `Config\Android\AndroidGame.ini`（`bStartInVR=True` + `bIsFBFoveationEnabled=True`）、`Config\Windows\WindowsGame.ini`（`bStartInVR=False`）与 `Config\Windows\WindowsInput.ini`。<br>3. 清理两份 `*Engine.ini` 中的无效 `config=Game`/`config=Input` 节并补充清晰注释。 |
| **P0-4** | `scripts/windows/02_editor_setup_farside_level.py`<br>`ue_upgrade/Source/FarsideDriftCore/Private/FarsideEVACharacter.cpp` | **错误重力属性名 + 双重 1/6G 叠加（1/36G 失重飞天）**：<br>1. Python 脚本第 594 行写入 `world_gravity_z`（运行时瞬态只读属性），UE 5.5 `AWorldSettings` 的可编辑属性名实为 **`global_gravity_z`**，运行必抛异常。<br>2. 一旦关卡 `global_gravity_z` 设为 `-162.0`，`AFarsideEVACharacter` 又叠加 `GravityScale = 0.165f`，导致实际重力仅 `-26.73 cm/s²`（**1/36G**），轻按空格会腾空 21.6 米滞空 25 秒。 | 关卡自动配置脚本重力设置报错；若重力生效则 1/6G EVA 物理彻底失控。 | 1. `02_editor_setup_farside_level.py` 改为设置 `global_gravity_z = -162.0`，同时清理克隆关卡内遗留非 Farside Pawn 的 `auto_possess_player`（防止 `BP_FirstPersonCharacter` 抢占 `Player0`），并替换弃用的 `datetime.utcnow()`。<br>2. `AFarsideEVACharacter::BeginPlay()` / `PossessedBy()` 新增 `CalibrateLunarGravityScale()`，按 `162.0 / |World->GetGravityZ()|` 动态标定 `GravityScale`，无论世界重力是 `-980` 还是 `-162` 均精确锁定真实 1/6G。 |
| **P0-5** | `ue_upgrade/Source/FarsideDriftCore/Private/FarsideDriftGameMode.cpp` | **着陆区射线自命中 + 遗留 Pawn 劫持风险**：<br>1. `ResolveLandingZoneAnchor()` 与 `ProjectToLunarSurface()` 在 `ECC_Visibility` 通道下未忽略 `APawn` 与任务 Actor，会直接打中出生在 `PlayerStart` 处的 `AFarsideCockpitPawn::HullCollision` 顶面（`+115cm`），导致着陆区与信标悬空。<br>2. 若 `SpaceVR.umap` 中残留设了 `AutoPossessPlayer=Player0` 的旧版 `BP_FirstPersonCharacter`，`ActiveCockpitPawn` 会保持 `nullptr` 导致游戏主循环无法启动。 | 着陆区基准高度偏移、信标生成错位，或在原地图上被旧蓝图角色劫持控制权。 | 1. 两个地表投影函数均忽略全部 `APawn`/`AFarsideRelayBeacon`/`AFarsideSpaceMailbox`，优先按 `ECC_WorldStatic` 追踪并保留过滤后的 `ECC_Visibility` 回退。<br>2. `ConfigureActiveCockpitForOrbit()` 在未找到座舱时主动生成 `AFarsideCockpitPawn`、强制 `PC->Possess()` 并隐藏禁用被抢占的旧遗留 Pawn。 |
| **P0-6** | `.gitignore` | 第 79 行无锚点规则 `Windows/` 在大小写不敏感的 macOS/Windows 文件系统下**直接匹配并忽略了整个 `scripts/windows/` 目录**（实测 `git check-ignore -v scripts/windows/00_inspect_rig_env.ps1` 命中 `.gitignore:79:Windows/`），同时也会误伤 `Config/Windows/`。 | 推送至 GitHub 公开仓库时，**全部 5 份 Windows 自动化脚本会被静默丢弃**，破坏开源可复现性与竞赛审核要求。 | 将打包产物目录改为根目录锚定（`/Windows/`、`/Android_ASTC/` 等），并显式添加 `!scripts/windows/`、`!Config/Windows/`、`!ue_upgrade/Config/Windows/`；已用 `git check-ignore` 复验 5 份脚本全部不再被忽略。 |

---

### 2.2 P1 级高危运行时、视听体验与压测诚信缺陷

| 编号 | 所在文件 | 缺陷根因（Root Cause） | 实际影响 | 已实施修复 |
| :--- | :--- | :--- | :--- | :--- |
| **P1-1** | `FarsideCockpitPawn.cpp`<br>`FarsideEVACharacter.cpp` | **空间面板朝向符号全反**：座舱左/中/右三联面板背板与左右 `UWidgetComponent` 以及桌面模式 EVA 腕表面板的 Yaw/Pitch 符号相反，导致文本正面 `-X` **朝座舱外侧和地板倾斜**，而不是呈凹面弧形面向飞行员双眼。 | 戴上 PICO 4 Ultra 后三联仪表板背离视角向外斜张、向下低头，严重破坏可读性与空间 UI 得分。 | 逐一完成三维法向量验算并修正为面向飞行员眼位的凹面弧形：`LeftPanelBacking(-12,-28,0)`、`CenterPanelBacking(-16,0,0)`、`RightPanelBacking(-12,+28,0)`；`LeftSpatialWidget(+12,+152,0)`、`CenterSpatialWidget(+16,180,0)`、`RightSpatialWidget(+12,-152,0)`；桌面腕表 `(-12,-22,0)`、VR 腕表 `(-35,0,0)`。 |
| **P1-2** | `FarsideCockpitPawn.cpp`<br>`FarsideRelayBeacon.cpp`<br>`FarsideSpaceMailbox.cpp` | 三处程序化 3D 空间音频均在 `USoundWaveProcedural` 上设置了 `bLooping = true`，且在 `QueueAudio` 前直接 `Play()`。 | UE 5.5 AudioMixer 对 `USoundWaveProcedural` 开启 `bLooping = true` 存在缓冲区下溢崩溃/停播隐患，且首帧立即触发欠载告警。 | 统一改为 `bLooping = false`（保留 `Duration = INDEFINITELY_LOOPING_DURATION`），并在 `Play()` 前预压入一帧静音 PCM 预热缓冲。 |
| **P1-3** | `FarsideSoakTestSubsystem.h`<br>`FarsideSoakTestSubsystem.cpp` | **30 分钟压测子系统四重隐患**：<br>1. `StopSoakTest(TEXT("PASS"))` 在 `ErrorCount > 0` 或 `CompletedSoakCycles == 0` 时三元表达式回退到 `Reason`（仍为 `"PASS"`）——**致命假通过漏洞**！<br>2. 退出时调用底层 `FPlatformMisc::RequestExit(false)` 而非优雅的 `RequestEngineExit()`，可能导致日志未刷盘。<br>3. 在 `Initialize()` 地图尚未加载前就采集 `InitialUsedPhysicalMB`，导致 `memory_growth_mb` 混入 ~1.5 GB 初始关卡加载内存，误报内存泄漏。<br>4. `SpaceMailboxDispatch` 阶段若 `EVA == nullptr` 将死等。 | 压测结论可能出现假 PASS 或误报内存泄漏；日志截断或 Bot 卡死。 | 1. 严格收口 `FinalStatus`：不满足 `bPassedCriteria` 时若 `Reason=="PASS"` 强制转为 `"FAIL"`。<br>2. 改用 `RequestEngineExit(TEXT("FarsideSoakTest completed cleanly"))`。<br>3. 拆分 `startup_used_physical_mb` 与 15 秒预热且关卡就绪后的稳态 `initial_used_physical_mb`。<br>4. 补充 `GetTickableGameObjectWorld()` 与 `SpaceMailboxDispatch` 下缺失 EVA 的自动切换保护。 |
| **P1-4** | `scripts/windows/04_run_30min_soak_test.ps1` | 当 `Saved/SoakTest/soak_summary.json` 缺失（`$soakSummaryObj -eq $null`）时，`$soakSummaryPassed` 默认保持 `$true`，导致**即使游戏内压测子系统从未运行也会判定 `PASS`**；且候选路径遗漏了根启动器对应的 `$exeDir\<Project>\Saved\SoakTest\`。 | 违背“绝不虚报压测通过”的赛事准入底线。 | 将 `$soakSummaryPassed` 默认值改为 `$false`（强制要求 `soak_summary.json` 存在且 `status=="PASS"` 且 `error_count==0`），并补齐根启动器子目录探测路径。 |
| **P1-5** | `FarsideCockpitPawn.h/.cpp`<br>`FarsideDriftGameMode.cpp` | 1. `SyncWorldFromLoadedSave()` 调用 `CompleteSafeTouchdown()` 时会**在读档过程中再次触发 `SaveMissionAtomic()`** 并弹出虚假“着陆成功”横幅。<br>2. 飞行中低速蹭到垂直墙壁/建筑侧面时因 `bHadCollisionHit` 为真直接触发半空锁死着陆。 | 读档误覆写存档并污染计数；擦碰基地墙壁会在半空中“着陆”。 | 1. `CompleteSafeTouchdown` 新增 `bool bSilentSyncFromSave = false`，读档同步传 `true` 静默恢复状态。<br>2. 碰撞着陆要求 `Hit.ImpactNormal.Z >= 0.45f`，低速擦墙改为速度反射阻尼而非半空着陆。 |
| **P1-6** | `FarsideCockpitPawn.h/.cpp`<br>`FarsideEVACharacter.h/.cpp` | 切换座舱 ↔ EVA 控制权时，UE 不会向旧 Pawn 补发 `IE_Released`，按住 `W`/`F`/`Space` 切换会导致按键状态永久粘滞。 | 切回座舱或 EVA 后自动持续推力或卡死交互键。 | 两类均覆写 `UnPossessed()` 并实现 `ClearHeldInputStates()`，切换控制权瞬间清零全部按键与轴缓存。 |
| **P1-7** | `FarsideSpaceMailbox.h/.cpp` | 1. 玩家在 EVA 状态下于太空邮箱确认 **结局 A（Return Burn）** 时直接调用 `Cockpit->InitiateReturnBurnLaunch()`，导致**空飞船独自升空、玩家被留在月面**。<br>2. 缺少 `MailboxId` 属性，`02_editor_setup_farside_level.py` 设置 `mailbox_id` 时产生回退告警。 | 结局 A 演出脱节；自动化脚本日志出现冗余告警。 | 1. 结局 A 点火前先调用 `GM->TransitionEVAToCockpit()` 让玩家登舱亲历返航升空。<br>2. 添加 `UPROPERTY(EditAnywhere, BlueprintReadWrite) FName MailboxId`。 |

---

### 2.3 P2 级文档、配置与资产一致性修复

| 编号 | 所在文件 | 偏差内容 | 已实施修复 |
| :--- | :--- | :--- | :--- |
| **P2-1** | `docs/03_UE55_OPENXR_ARCHITECTURE.md` | 第 126–135 行误将 NVIDIA 插件平台隔离字段写为 `"TargetAllowList": ["Win64"]`（UE 5.5 实际应为 `"SupportedTargetPlatforms": ["Win64"]`，`TargetAllowList` 仅限 `"Editor"`/`"Game"` 等目标类型）；另将 INI 键名误写为 `bSupportsOpenGLES` / `r.Mobile.MultiView` / `r.MobileMSAA`。 | 全部修正为与 UE 5.5 及 `01_sync_and_configure_project.ps1` / `Android_OpenXR_Overrides.ini` 一致的精确字段名，并补充 `AndroidGame.ini` 与 `-package` 说明。 |
| **P2-2** | `README.md` | 1. 第 7.3–7.4 节示例路径为 `G:\PICO_Moon_2026\SpaceVR.uproject` 且缺 `-package`，与脚本实际目录 `G:\PICO_Moon_2026\FarsideDrift\SpaceVR.uproject` 不一致。<br>2. 第 4.2 节 `-nohmd` 键鼠说明与 C++ 实际绑定不一致。<br>3. 第 6 节目录树未体现 `ue_upgrade/` 与 `scripts/windows/` 真实结构。 | 已全部与实际脚本和 C++ 绑定逐项对齐。 |
| **P2-3** | `docs/05_SUBMISSION_AND_VIBELAB_KIT.md`<br>`vibelab/vibelab.template.yaml` | 1. 桌面 `-nohmd` 操作说明与 C++ 绑定存在偏差。<br>2. `vibelab/assets/` 已有 7 张规格达标 JPG（`icon_1024x1024.jpg`、`poster_*`、`detail_01..04_*_2560x1440.jpg`），但校验脚本与模板指向不存在的 `vibelab/assets/screenshots/` 子路径，且 `package_name` 仍为占位符。 | 统一路径为 `vibelab/assets/detail_*.jpg`，填入 `package_name: "com.farsidedrift.pico2026"`，对齐桌面键位说明，并如实注明现有详情图为概念预览图、发布前须替换为真实实机截图。 |
| **P2-4** | `scripts/windows/03_build_win64_and_pico_apk.ps1` | 第 191 行仅拦截 `f:\100_项目` 前缀，未做整盘 `F:\` 与 `*spacevr_shoubing*` 防御。 | 加固为规范化全路径后拦截任意 `^f:\\` 与 `*spacevr_shoubing*` 路径。 |

---

## 3. 三大专项审查核对表（Audit Gate Verification）

### Gate A：UE 5.5 C++ 编译与跨平台健壮性审查

| 检查项 | 审查结果 | 备注 |
| :--- | :---: | :--- |
| `.generated.h` 位于所有 UHT 头文件最后一行 | **PASS** | 全部 9 个含 `UCLASS/USTRUCT/UENUM` 的头文件已自动化脚本校验通过 |
| 全部 `UCLASS` / `USTRUCT` 导出宏 `FARSIDEDRIFTCORE_API` | **PASS** | 全部导出类与结构体均已校验 |
| IWYU 头文件完整性（含新增 `InputCoreTypes.h`、`CoreGlobals.h`） | **PASS** | 静态核验无缺失类型前向声明或值成员不完整类型；实际 MSVC/NDK 编译 `[PENDING WINDOWS EXECUTION]` |
| UE 5.5 弃用 API 清理（`SetupAttachment`、`EAllowShrinking::No`、`RequestEngineExit`、`EHMDTrackingOrigin::Local`/`LocalFloor`） | **PASS** | 已替换 `FPlatformMisc::RequestExit`，核验 `Local`/`LocalFloor` 与 `EAllowShrinking::No` 为 UE 5.5 合法 API |
| 模块依赖完备性（`UMG`、`HeadMountedDisplay`、`XRBase`、`Json`、`AudioMixer` 等） | **PASS** | 零 Win64 专有头文件依赖，Win64 与 Android ARM64 共用同一套 C++ 代码 |
| `FarsideDriftCore` 主/副模块自动共存机制 | **PASS** | `FarsideDriftCore.Build.cs` 按 `Source/SpaceVR/SpaceVR.Build.cs` 存在性自动切换 `IMPLEMENT_PRIMARY_GAME_MODULE` vs `IMPLEMENT_GAME_MODULE` |

### Gate B：PICO OpenXR 与 Android ARM64 Vulkan 打包审查

| 检查项 | 审查结果 | 备注 |
| :--- | :---: | :--- |
| 7 个 Win64-only NVIDIA 插件（`DLSS`, `NIS`, `Streamline*`, `DLSSMoviePipelineSupport`）隔离 | **PASS** | `01` 默认在 `.uproject` 中禁用并加 `SupportedTargetPlatforms=["Win64"]`；`03` 在 Android 打包前执行阻断式预检 |
| `bBuildForArm64=True`, `bSupportsVulkan=True`, `bBuildForVulkan=True`, `bBuildForES31=False` | **PASS** | `DefaultEngine.ini` 与 `AndroidEngine.ini` 双重固化 |
| `AndroidFileServer` Shipping 打包修复 | **PASS** | `.uproject` 显式 `"Enabled": false` + INI 禁用 `bEnablePlugin`/`bIncludeInShipping`/`bCompileAFSProject` |
| `config=Game` VR 启动与 FFR 设置归位 | **PASS** | `01` 自动写入 `Config/Android/AndroidGame.ini`（`bStartInVR=True`, `bIsFBFoveationEnabled=True`）及 `Config/Windows/WindowsGame.ini`（`bStartInVR=False`） |
| `RunUAT BuildCookRun` 包含 `-package` 生成真实 `.apk` | **PASS** | 修复 P0-1 后已补齐 `-package`，真实打包 `[PENDING WINDOWS EXECUTION]` |
| PICO OS Manifest VR 标签 | **PASS** | `ExtraApplicationSettings=<meta-data android:name="pvr.app.type" android:value="vr" />` |

### Gate C：赛事规则、原工程保护与零捏造诚信审查

| 检查项 | 审查结果 | 备注 |
| :--- | :---: | :--- |
| `05_SUBMISSION_AND_VIBELAB_KIT.md` 简介前缀精确等于 `【PICO Space Program 参赛作品】` | **PASS** | 中文版、英文版及 `vibelab.template.yaml` 均已自动化脚本验真 |
| 历史获奖作品如实披露（《望宇逐月 Cosmic Embodiment》，国赛三等奖，2025-10，证书号 `2025238693`，蔡智鑫第一作者排名第 1） | **PASS** | `README.md`、`01`、`03`、`04`、`05`、`vibelab.template.yaml` 信息完全一致 |
| 原 `F:\` 工程 100% 只读保护 | **PASS** | `00`、`01`、`02`、`03`、`04` 全部含只读边界与防误写熔断，零写入 `F:\` 路径 |
| 零捏造测试结果/FPS/真机数据 | **PASS** | 所有 Windows 编译/打包/压测/头显指标均诚实标注 `[PENDING WINDOWS EXECUTION]` 或 `[PENDING HEADSET TEST]` |
| Vibe Lab JPG 图像格式/像素/体积预检（`sips` 实测） | **PASS（格式）** | 7 张 JPG 像素与体积 100% 合规；详情截图待实机替换 `[PENDING WINDOWS EXECUTION / HEADSET CAPTURE]` |

---

## 4. 下一阶段（Windows 工作站 & PICO 4 Ultra 真机）必须执行的实证验证

1. **`[PENDING WINDOWS EXECUTION]`** 在 Windows 主机运行 `scripts/windows/00_inspect_rig_env.ps1` 验证 UE 5.5、MSVC、Android SDK/NDK/JDK 17 与 `F:\` 原始工程状态。
2. **`[PENDING WINDOWS EXECUTION]`** 运行 `scripts/windows/01_sync_and_configure_project.ps1`，核查 `G:\PICO_Moon_2026\FarsideDrift\SpaceVR.uproject`、`Config\Android\AndroidGame.ini` 与 `Config\Windows\WindowsGame.ini` 生成无误，且 `F:\` 原目录修改时间零变化。
3. **`[PENDING WINDOWS EXECUTION]`** 运行 `scripts/windows/03_build_win64_and_pico_apk.ps1 -Target All -Config Development -RunLevelSetupBeforeCook`，验证：
   - `FarsideDriftCore` 在 Win64 与 Android ARM64 双目标均 **0 编译/链接错误**；
   - `02_editor_setup_farside_level.py` 成功生成 `/Game/Maps/FarsideDrift_Main` 且 `global_gravity_z = -162.0` 写入成功；
   - 产出可运行的 Win64 `.exe` 与 Android ARM64 Vulkan `.apk`（含真实 SHA-256）。
4. **`[PENDING WINDOWS EXECUTION]`** 运行 `scripts/windows/04_run_30min_soak_test.ps1 -DurationMinutes 30`，验证 30 分钟连续无崩溃、无卡死、`soak_summary.json` 实测 `status == "PASS"` 且全 3 结局与原子存档往返通过。
5. **`[PENDING HEADSET TEST]`** 通过 `adb install -r` 安装至 PICO 4 Ultra（PICO OS 6），实测安装/启动/摘镜恢复/退出、72/90Hz 帧率稳定度、凹面座舱三联空间窗清晰度、PICO 双手柄摇杆/扳机响应、3D 空间音频、完整 3 结局及 30 分钟真机连续运行稳定性，并采集实机截图替换 `vibelab/assets/detail_*.jpg`。
