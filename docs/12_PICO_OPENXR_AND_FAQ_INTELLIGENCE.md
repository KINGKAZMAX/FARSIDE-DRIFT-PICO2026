# PICO Unreal OpenXR (UE 5.5) / PICO OS 6 部署与 PICO Space Program 2026 技术情报简报

> **文档编号**：`docs/12_PICO_OPENXR_AND_FAQ_INTELLIGENCE.md`  
> **调研时间**：2026-12-19（由独立 Research Subagent 交叉核验 `developer.picoxr.com`、`developer-cn.picoxr.com`、`dev.epicgames.com`、Khronos OpenXR Registry 与本地 `pico-release-cli` / `release-to-vibelab` 规范）

---

## 一、UE 5.5 + PICO Unreal OpenXR（Android ARM64 Vulkan）官方打包硬指标

| 配置项 | 官方核验规格 | 关键坑点与说明 |
| :--- | :--- | :--- |
| **Android NDK** | **NDK r25b (`25.1.8937393`)**（Epic UE 5.5 官方校验基线；`r25c` / `25.2.9519653` 同属 r25 族一般兼容） | **切勿在 UE 5.5 升级到 NDK r26/r27**（r27c 用于 UE 5.6+；r26/r27 在 UE 5.5 会触发 C++/Gradle 编译失败）。配套 **Android Studio Koala (2024.1.2)** + **OpenJDK 17**，使用 `Engine/Extras/Android/SetupAndroid.bat` 或 Turnkey 对齐环境。 |
| **SDK / MinSDK / TargetSDK** | **Target / Compile SDK: API 34**（Android 14，UE 5.5 基线）；**MinSDK: API 29**（兼容 PICO 4 与 PICO 4 Ultra；UE 5.5 最低引擎安装下限为 26）；**NDK API Level: `android-29`** | 若具体版本 PICO OpenXR 插件要求更高 API（如 `MinSDK=32`），需确保 `NDKAPILevel` 与 `MinSDKVersion` 对齐，且不要把 `TargetSDK` 降低于 34。 |
| **架构与图形后端** | **ARM64 Only**（`bBuildForArm64=True`, `bBuildForX8664=False`）；**Vulkan Only**（`bSupportsVulkan=True`, `bBuildForVulkan=True`, `bBuildForES31=False`, `bSupportsVulkanSM5=False`）；纹理格式 **Android ASTC** | PICO 现代 OpenXR 管线要求 **Vulkan**；禁用 OpenGL ES 3.2 可避免错误回退与着色器管线冲突。 |
| **AndroidManifest 关键声明** | 1. `<meta-data android:name="pvr.app.type" android:value="vr" />`（`<application>` 下）<br>2. `<category android:name="org.khronos.openxr.intent.category.IMMERSIVE_HMD" />`（主 Launcher `<intent-filter>` 下；兼容旧版可并存 `com.picovr.intent.category.VR`）<br>3. Vibe Lab 特性声明（如 `<meta-data android:name="controller" android:value="1" />` 对应 `controller_support`） | 缺少 `pvr.app.type=vr` 或 `IMMERSIVE_HMD` 会导致应用在 PICO OS 中以 **2D 平面窗口**启动而非立体沉浸模式。最终 APK 须用 `apkanalyzer manifest print` 核验。 |
| **OpenXR 控制器 Interaction Profiles** | • **PICO Neo 3**：`XR_BD_controller_interaction` → `/interaction_profiles/bytedance/pico_neo3_controller`<br>• **PICO 4 / 4 Pro**：`XR_BD_controller_interaction` → `/interaction_profiles/bytedance/pico4_controller`<br>• **PICO 4 Ultra / PICO Space Pro**：`XR_BD_ultra_controller_interaction`（OpenXR SDK 1.1.53+）→ `/interaction_profiles/bytedance/pico_ultra_controller_bd`<br>• **眼手交互**：`XR_EXT_eye_gaze_interaction` + `XR_EXT_hand_interaction` / `XR_EXT_hand_tracking` | Unreal 原生内置 `PICOController` 插件直到 **UE 5.8+** 才内置。**UE 5.5 必须安装/启用 PICO Unreal OpenXR 插件**，并在输入层保留标准 MotionController 轴回退绑定，避免在 PICO 4 Ultra / Space Pro 上回落到失效 profile。 |
| **APK / OBB 体积上限** | 单 APK 上限 **2 GB**；超出需拆 OBB（单 OBB 上限 **4 GB**） | 若打成 APK+OBB，必须通过 `Install_<Project>-arm64.bat` 或手动将 `.obb` 推至 `/sdcard/Android/obb/<packageName>/`。 |

---

## 二、UE 5.5 Android APK 在 PICO 头显上的常见启动崩溃原因与精确修复

1. **AndroidFileServer (AFS) 与 APK/OBB 数据打包冲突**：
   - 未勾选 `bPackageDataInsideApk=True` 时直接 `adb install` 漏推 `.obb` 会报 `Failed to open descriptor file`。若包体 `< 2 GB` 强制开启单 APK 自包含；若 `> 2 GB` 则必须随提交包交付 `.obb` 与安装脚本。
   - Shipping 包禁用 AFS 联网与外启（`bAllowNetworkConnection=False`, `bAllowExternalStartInShipping=False`），并在真机执行**息屏/亮屏 + 摘戴头显恢复**冒烟测试（核验 PICO 官方 FAQ 记录的 AFS 息屏唤醒行为）。
2. **Vulkan Pipeline Cache 崩溃兜底**：
   - 严格锁定 Vulkan Only（禁用 ES3.1/SM5）。若在 Adreno/XR2 真机冷启动阶段通过 `adb logcat -s "Unreal" "Vulkan" "DEBUG" "libOpenXR"` 捕获到 Vulkan `SIGSEGV`，立即在 `AndroidEngine.ini` 切换 `r.Vulkan.EnablePipelineCache=0`、`r.Vulkan.OfflinePipelineCache=0`、`r.Vulkan.ChunkedPipelineCache=0`、`r.ShaderPipelineCache.Enabled=0` 复测，并核查关闭 `OpenXR Allow Depth Layer`。
3. **Mobile Multi-View、Instanced Stereo、Mobile HDR 与 MSAA 冲突**：
   - Android 移动端黄金稳定管线：**Forward Shading + `r.MobileHDR=False` + `vr.MobileMultiView=True` + `vr.InstancedStereo=False` + `MSAA 2x/4x`**。
   - `vr.InstancedStereo=True` 仅保留在 `Win64_OpenXR_Overrides.ini`（Desktop/PCVR），**严禁留在 Android 覆写中**。切换渲染管线后须清空 `Intermediate/`、`Saved/`、`DerivedDataCache/` 重新 Cook。
4. **Shader Permutation Bloat 防护**：
   - 开启 `r.DiscardUnusedQuality=1`，显式关闭 Lumen、VSM、Distance Fields、Mobile HDR、Virtual Textures 与 Editor 内容，避免移动端 PSO 爆炸。
5. **Android 13/14 (TargetSDK 34) 运行时权限阻塞**：
   - `FARSIDE DRIFT` 仅使用双手柄（`controller_support`），最终 APK Manifest 必须剔除无关危险权限（`RECORD_AUDIO`、`CAMERA`、`MANAGE_EXTERNAL_STORAGE` 等），防止在 `xrBeginSession` 期间弹系统权限框阻塞黑屏。

---

## 三、PICO OS 6 Shared Space / Full Space 与多窗口架构规范

- **Shared Space（共享空间）**：系统多任务 3D 桌面态，通过 `WindowContainer`（`Form.Planar` / `Form.Volumetric`，Kotlin SDK 中 1:1 映射 `ComponentActivity`）或 Unity `SpatialCamera` 的 **Bounded / Constrained** 模式运行。
- **Full Space（全沉浸空间）**：独占空间视口与底层感知能力，Kotlin SDK 通过 `openStage("<StageId>", StageStyle.Full | StageStyle.Progressive)` 进入、`closeStage()` 退回 Shared Space；Unity SDK 通过 `SpatialCamera` **Unbounded / Unconstrained** 模式切换。
- **双轨协同策略（本项目架构）**：
  - 主参赛作品 **`FARSIDE DRIFT`（UE 5.5 + OpenXR）**：以 `pvr.app.type=vr` + `IMMERSIVE_HMD` 全沉浸独占 Full Space 运行，主打电影级 7 幕航天体验与 1/6G 实机压测。
  - 伴随工程 **`companion_unity_spatial/`（PICO Unity Spatial + OpenXR）**：完整示范 PICO OS 6 Shared Space（有界多窗口轨道遥测面板 + 太空邮箱面板）与 Full Space（无界月背沉浸轨道视图）切换规范及 HLSL 全息 Shader。

---

## 四、PICO Space Program 2026 赛程与 Vibe Lab 提交规范核验

- **中国区截止时间**：**2026 年 12 月 19 日 09:00（北京时间）**（初筛 12/19–12/23 → 12/24 公布入围 → 12/26 北京大钟寺 F3 Lecture Room 线下决赛路演）。
- **GitHub 与 Vibe Lab 同步铁律**：
  - 提交 `https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026` 及 40 位 Commit SHA；`vibelab.yaml` 必须入 Git，`.vibelab/` 与根目录 `assets/` 必须保持 gitignored。
  - `app.description` 必须以 **`【PICO Space Program 参赛作品】`** 开头。
  - `version.name` 必须采用 **`V<major>.<minor>.<patch>`**（本项目统一锁定为 **`V2.0.0`**），并与 `AndroidEngine.ini` 的 `VersionDisplayName=V2.0.0` 及最终 APK 的 `android:versionName="V2.0.0"` 三方完全一致。
  - `pico-release-cli-cn --json commit` 成功后，**必须由开发者本人在浏览器打开 `data.preview_url` 手动勾选法律协议**，随后执行 `push --wait`。

---

## 五、基于本次调研已立即落地的本仓库配置修复（Audit Remediation Log）

| 缺陷级别 | 发现项 | 已执行修复 |
| :--- | :--- | :--- |
| **BLOCKER** | `vibelab.yaml` (`2.0.0`) 与 `Android_OpenXR_Overrides.ini` (`1.0.0`) 版本不一致且缺少 `V` 前缀 | 统一对齐为 **`V2.0.0`**（`vibelab.yaml` + `Android_OpenXR_Overrides.ini` + `Win64_OpenXR_Overrides.ini`） |
| **HIGH** | `Android_OpenXR_Overrides.ini` 误留 `vr.InstancedStereo=True`（与 `vr.MobileMultiView=True` 冲突） | 改为 `vr.InstancedStereo=False`（仅在 Win64 保留 `True`） |
| **HIGH** | `Android_OpenXR_Overrides.ini` 默认 `bPackageDataInsideApk=False` 易致单 APK 缺 OBB 闪退 | 改为 `bPackageDataInsideApk=True`（若 Cook 超 2 GB 由打包脚本自动提示切 OBB 模式） |
| **MEDIUM** | 缺少 `<meta-data android:name="controller" android:value="1" />` 与 Vulkan Pipeline Cache 真机兜底说明 | 已补充至 `Android_OpenXR_Overrides.ini` 与 `03_build_win64_and_pico_apk.ps1` Manifest 检查清单 |
