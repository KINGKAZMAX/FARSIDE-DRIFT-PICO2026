# FARSIDE MISSION CONTROL — Spatial Shared-Space Companion (Unity 6 / 2022.3 LTS + PICO OpenXR)

> **主作品**：**FARSIDE DRIFT（月背漂流）** — PICO Space Program 2026（中国区 · 沉浸内容创作 · 主线为 Unreal Engine 5.5 OpenXR）  
> **伴生空间模块**：**FARSIDE MISSION CONTROL** — 面向 **PICO OS 6 Shared Space（共享空间透视沙盘）/ Full Space（全空间沉浸 VR）** 与 **Unity 6 / 2022.3 LTS + PICO Unity OpenXR / PICO Spatial SDK** 打造的轻量、模块化、零依赖报错空间计算伴生模块  
> **构建与实机状态**：`[PENDING UNITY WINDOWS BUILD]` / `[PENDING HEADSET TEST]`（当前仅在 macOS 侧完成静态代码、Single-Pass Stereo Shader 宏与剧本一致性审查，绝不虚构任何未执行的编译帧率或真机数据）

---

## 1. 模块定位与历史作品如实披露

### 1.1 与 UE 5.5 主工程的协同关系
本目录 `companion_unity_spatial/` 是主线作品 **FARSIDE DRIFT**（UE 5.5 C++ 核心模块 `ue_upgrade/Source/FarsideDriftCore/`）的 **Unity 空间计算伴生模块**：
- **既可作为独立空间应用运行**：直接放入 PICO `quickstart-unity` 或 `pico-cli` 生成的 Unity 工程，即可在 **PICO OS 6 Shared Space** 桌面透视空间中以全息沙盘形态预览「月神九号（SELENE-09）」近月轨道漂移、3 座月背中继校准与「太空邮箱（Space Mailbox）」T+1.28s 光学上行回信；一键即可无缝展开为 **Full Space** 全空间 360° 沉浸指挥台。
- **零外部包强耦合（Drop-In Zero-Error）**：核心脚本仅依赖 Unity 内置 `UnityEngine`、`UnityEngine.UI`、`UnityEngine.XR`（原生 OpenXR `InputDevices` + `XRDisplaySubsystem`），通过 `#if ENABLE_INPUT_SYSTEM` / `#elif ENABLE_LEGACY_INPUT_MANAGER` 自动兼容 Unity 6 新输入系统与 Unity 2022.3 LTS 旧输入管理器，并提供可直接挂载到 **XR Interaction Toolkit (`XRGrabInteractable`)** 的公开回调钩子。

### 1.2 历史获奖作品如实披露（遵循竞赛诚信条款）
主作品 **FARSIDE DRIFT** 系在团队既有获奖原型 **《望宇逐月 Cosmic Embodiment》**（第十三届全国大学生数字媒体科技作品及创意竞赛 **全国总决赛三等奖（国际赛）**，2025-10，证书号 `2025238693`，第一作者：**蔡智鑫**，排名第 1）基础上完成的底层重构与玩法升级；本 `companion_unity_spatial/` 目录下的全部 Unity C# 脚本、Single-Pass Instanced Stereo HLSL 着色器与空间交互架构均为 **2026 赛季 100% 全新原创编写**。

---

## 2. 文件清单与核心能力映射

```text
companion_unity_spatial/
├── README.md                                                     # 本集成指南（pico-cli + quickstart-unity + PICO OpenXR）
└── Assets/
    └── FarsideSpatial/
        ├── Scripts/
        │   ├── FarsideSpatialOrbitManager.cs                     # Shared/Full Space 模式感知、3D 全息月球仪抓握缩放旋转、3 节点中继与惯性漂移物理
        │   ├── FarsideMultiWindowHUD.cs                          # 1.4m 立体弧面三联空间窗口（遥测/中继/太空邮箱）、视线+手柄射线聚焦与地平线锁定
        │   └── FarsideSpaceMailboxPanel.cs                       # 太空邮箱状态机（T+1.28s 单程光行时上行 + 3 份月面证物 + 3 封双语地球回信结局）
        └── Shaders/
            └── FarsideLunarHologram.shader                       # URP/Built-in 双兼容 Single-Pass Instanced Stereo VR 菲涅尔+琥珀扫描线月球全息着色器
```

### 与 UE 5.5 核心模块及叙事脚本的一致性对照

| 维度 | UE 5.5 主模块 (`FarsideDriftCore` & `docs/02`) | Unity Spatial 伴生模块 (`FarsideSpatial`) |
| :--- | :--- | :--- |
| **任务与前哨设定** | `SELENE-09` / `DUSK-4` / `FARSIDE-1` / 艾特肯脊四号站 (`46.8°S`) | `FarsideSpatialOrbitManager.cs` 完全一致的遥测字段与坐标 |
| **三座月背中继** | `RELAY_ALPHA` / `RELAY_BETA` / `RELAY_GAMMA` (`Offline/Aligning/Online`) | `FarsideRelayAlignmentState` + 3D 月球仪月背节点指示球与触觉反馈 |
| **三联空间悬浮窗** | 距眼 `1.25–1.40m`，左右翼 `±34°`，深空半透底板 `#0B1118` | `FarsideMultiWindowHUD.cs` 默认 `1.40m` 弧面，Shared Space 自动收束至 `1.28m / ±27°` |
| **防晕与舒适度** | 零 Roll 地平线锁定、`MaxPhysicsDeltaTime = 0.033f`、摘镜暂停 | `MaxSafeDeltaTime = 0.033f`、`±22°` 偏航死区惰性跟随、`Roll = 0°`、`OnApplicationFocus/Pause` 挂起 |
| **太空邮箱与三结局** | `EVD-01/02/03` + `STANCE_RETURN/STAY/DRIFT` + `PS_FAMILY/CONTROL/FUTURE` + 三结局 | `FarsideSpaceMailboxPanel.cs` 完整复刻中英双语回信组装与 `OrbitalReturn` / `FarsideWatch` / `DriftBeacon` |
| **地月光行时仿真** | 384,400 km 跨月窄带 L2 光学转发 | `T+1.28s` 单程光学上行（`UplinkTransmitting`）+ `2.56s` 往返解码回信状态机 |

---

## 3. `pico-cli` + `quickstart-unity` 快速集成指南

> 以下 `pico-cli` 命令严格对齐当前实装版本 `pico-cli project --help` 与 `pico-cli project create --help` 输出；实际 Unity 编译与 APK 打包需在安装 Unity Editor 与 Android NDK 的 Windows/macOS 开发机上执行（当前状态：`[PENDING UNITY WINDOWS BUILD]`）。

### 步骤 1：初始化 PICO CLI 与 Unity 平台插件

```bash
# 1. 首次使用执行用户级初始化（安装通用插件与管理子 CLI）
pico-cli setup

# 2. 检查本机工具链与 PICO 环境就绪度
pico-cli doctor --format json

# 3. 为目标 Unity 工程目录配置 Unity 平台支持
mkdir -p ./farside-unity-host
pico-cli project configure --platform unity --project ./farside-unity-host --agent-tool current --yes --format json
```

### 步骤 2：基于 `pico-cli` 模板或 `quickstart-unity` 创建宿主工程

按目标形态二选一（或参考官方 **`quickstart-unity`** 工程模板）：

```bash
# 方案 A（推荐）：使用 PICO Spatial Unity 模板（原生支持 PICO OS 6 Shared Space <-> Full Space）
pico-cli project create --sdk-type unity --template picospatial --dir ./farside-unity-host

# 方案 B：使用 PICO Unity OpenXR 模板（标准 OpenXR + PICO Feature Group）
pico-cli project create --sdk-type unity --template openxr --dir ./farside-unity-host

# 方案 C：使用经典 PICO XR SDK 模板
pico-cli project create --sdk-type unity --template picoxr --dir ./farside-unity-host
```

> 若直接使用 PICO 官方 **`quickstart-unity`** 示例仓库，只需克隆/解压 `quickstart-unity` 后用 Unity 2022.3 LTS 或 Unity 6 打开即可作为宿主工程。

### 步骤 3：拷入 `FarsideSpatial` 模块

将本目录下的 `Assets/FarsideSpatial/` 完整复制到宿主 Unity 工程的 `Assets/` 目录中：

```bash
cp -R ./companion_unity_spatial/Assets/FarsideSpatial ./farside-unity-host/Assets/
```

目录到位后，在 Unity Editor 中等待脚本编译完成（无额外第三方 DLL 或特定 XRI 版本强制依赖）。

### 步骤 4：配置 PICO Unity OpenXR 与 Shared Space / Full Space

在 Unity Editor 中依次检查以下设置（`[PENDING UNITY WINDOWS BUILD]`）：

1. **Build Profile / Platform**：切换至 **Android**，Architecture 勾选 **ARM64**，Scripting Backend 设为 **IL2CPP**，Minimum API Level 设为 **Android 10 (API 29)+**（PICO OS 6 推荐 API 32+）。
2. **Graphics & Stereo Rendering**：
   - `Player Settings -> Other Settings -> Graphics APIs`：优先 **Vulkan**（可移除 OpenGLES3 以降低着色器变体膨胀）。
   - `XR Plug-in Management -> OpenXR`：启用 **PICO** Feature Group，将 **Render Mode** 设为 **Single Pass Instanced**（与 `FarsideLunarHologram.shader` 中的 `UNITY_VERTEX_INPUT_INSTANCE_ID` / `UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO` / `UNITY_SETUP_STEREO_EYE_INDEX_POST_VERTEX` 精确匹配）。
3. **Shared Space（透视共享空间）与 Full Space（全空间沉浸）配置**：
   - 在 PICO Spatial / OpenXR Manifest 与 PICO Feature 设置中启用 **Spatial / Passthrough Alpha Blend** 支持。
   - `FarsideSpatialOrbitManager` 会自动轮询 `XRDisplaySubsystem.displayOpaque`：
     - 检测到透明混合（Shared Space）时，自动将相机 Clear Flags 切换为 `SolidColor (0, 0, 0, 0)`、隐藏星空穹顶、将月球全息仪收束至 `0.42m` 桌面沙盘尺寸，并将三联 HUD 收拢至 `1.28m / ±27°`。
     - 检测到不透明全空间（Full Space）时，自动启用深空 Skybox/背景、激活星空穹顶、将月球仪放大至 `0.82m` 指挥台比例，并展开 `1.40m / ±34°` 全立体弧面 HUD。
   - 如通过 PICO Spatial SDK 原生回调监听空间切换，直接调用 `orbitManager.NotifyExternalSpaceModeChanged(bool isFullSpace)` 即可同步状态。
4. **XR Interaction Toolkit（可选增强）**：
   - 无需 XRI 即可使用内置 OpenXR `InputDevices`（双手捏合/握持缩放、单手抓握旋转、射线聚焦与扳机点击）。
   - 如场景已安装 XRI 2.x/3.x，可在 `FarsideLunarOrbitGlobe` 上挂载 `XRGrabInteractable`，并将 `Select Entered` / `Select Exited` 事件分别绑定至 `FarsideSpatialOrbitManager.OnXRGrabStart()` 与 `OnXRGrabEnd()`。

### 步骤 5：1 分钟搭建可运行场景

1. 打开 `quickstart-unity` 或模板默认 XR 场景（确认已有 `XR Origin` + `Main Camera`）。
2. 创建一个空物体命名为 `FarsideMissionControlRoot`。
3. 依次向其挂载以下 3 个组件（全部支持自动发现彼此与主相机）：
   - `FarsideSpatialOrbitManager`
   - `FarsideSpaceMailboxPanel`
   - `FarsideMultiWindowHUD`
4. 点击 **Play**（桌面预览）或打包 Android ARM64 Vulkan APK 部署至 PICO 4 Ultra / PICO OS 6 模拟器：
   - 若未手动指定外部 Mesh/Canvas，模块将自动生成挂载 `FarsideSpatial/LunarHologram` 着色器的 3D 月球仪、轨道环、L2 中继星、`DUSK-4` 轨迹标与 3 联世界空间 UI 面板。

---

## 4. 操作指南（PICO OpenXR 手柄 + 桌面键鼠回退）

| 功能动作 | PICO OpenXR 手柄 / 空间交互 | Unity Editor 桌面键鼠回退 |
| :--- | :--- | :--- |
| **旋转 3D 月球全息仪** | 单手按住 `Grip` 或 `Trigger` 拖拽旋转 | 鼠标左键拖拽空白区域 |
| **缩放 3D 月球全息仪** | 双手同时按住 `Grip` / `Trigger` 捏合拉远拉近（`0.25m – 1.35m`） | 鼠标滚轮上下缩放 |
| **切换 Shared Space / Full Space** | 射线指向左窗（Window L）按 `Trigger` | `M` 键，或左键点击左窗 |
| **校准 3 座月背中继（Alpha/Beta/Gamma）** | 按住右手 `A` 键，或射线点击中窗（Window C） | 长按 `1` / `2` / `3`，或点击中窗 / 3D 月球仪节点 |
| **姿态阻尼稳定（SAS）** | —（可在左窗扩展绑定） | `Left Shift` |
| **专注模式（折收/展开左右翼窗口）** | 左手柄 `Y` 键 | `H` 键 |
| **地平线一键重校准（0° Roll）** | 系统 Recenter | `C` 键 |
| **太空邮箱：切换语言（ZH / EN）** | 调用 `ToggleLanguage()` | `L` 键 |
| **太空邮箱：装载证物 / 选立场 / 换附言** | 绑定 UI 按钮至公开方法 | `E`（证物） / `Tab` 或 `7/8/9`（立场与终章协议） / `P`（附言） |
| **太空邮箱：拉闸上行 (T+1.28s) / 执行终章** | 射线指向右窗（Window R）按 `Trigger` | `Space` / `Enter` 或点击右窗 |
| **重置轨道与中继状态** | 调用 `ResetOrbitalMissionState()` | `R` 键 |

---

## 5. 验证状态表（诚信披露）

| 检查项 | 当前状态 | 说明 |
| :--- | :--- | :--- |
| **4 份 Unity 源码与着色器静态审查** | **已完成（macOS 静态检查）** | 已核验 C# 命名空间、`#if ENABLE_INPUT_SYSTEM` / `ENABLE_LEGACY_INPUT_MANAGER` 兼容、Unity 2022.3 / Unity 6 API 兼容（`LegacyRuntime.ttf`、`FindAnyObjectByType`）、Single-Pass Instanced Stereo 宏完整性与 `docs/02` 双语剧本一致性 |
| **Unity 2022.3 LTS / Unity 6 Editor 编译与运行** | `[PENDING UNITY WINDOWS BUILD]` | 需在安装 Unity Editor 的 Windows/macOS 工作站导入宿主工程并验证零编译错误、零运行报错 |
| **URP & Built-in RP Shader SPIR-V / Vulkan 实测** | `[PENDING UNITY WINDOWS BUILD]` | 需在 Unity Editor 分别切换 URP 与 Built-in RP 检查 `FarsideSpatial/LunarHologram` 材质预览与 SRP Batcher 兼容状态 |
| **Android ARM64 Vulkan APK 打包** | `[PENDING UNITY WINDOWS BUILD]` | 需在配置 Android SDK / NDK / IL2CPP 的环境中执行 `pico-cli app install` 部署 |
| **PICO 4 Ultra / PICO OS 6 真机 Shared/Full Space 测试** | `[PENDING HEADSET TEST]` | 需在真机/PICO 模拟器验证透视融合、72/90Hz 立体帧率、双手捏合缩放与手柄触觉脉冲 |

> **零造假声明**：本仓库不填写任何未经实机测量获得的 FPS、渲染耗时、Draw Call 数值或包体大小；相关数据将在 Windows Unity 构建与 PICO 4 Ultra 真机测试完成后据实回填。
