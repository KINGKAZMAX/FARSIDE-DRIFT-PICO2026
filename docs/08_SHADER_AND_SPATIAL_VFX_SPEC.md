# 08 — Shader & Spatial VFX Technical Specification (`FARSIDE DRIFT`)

> **Competition**: PICO Space Program 2026 (China Region) — 沉浸内容创作 · Unreal OpenXR SDK (PICO OS 6 / PICO 4 Ultra / Full Space Immersive VR)  
> **Title**: *FARSIDE DRIFT*  
> **Original Award-Winning Work (Truthful Disclosure)**: Upgraded & refactored from **《望宇逐月 Cosmic Embodiment》 (`SpaceVR_ShouBing`)**, 第十三届全国大学生数字媒体科技作品及创意竞赛全国总决赛三等奖（国际赛，2025-10，证书号 `2025238693`，蔡智鑫第一作者排名第 1）。原获奖工程路径 `F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\` 始终保持 **100% 只读零改动**，全部竞赛开发与编译仅在隔离工作副本 `G:\PICO_Moon_2026` 中执行。  
> **Verification Honesty Notice**: 本规范对应的 C++ 组件与 HLSL `.usf` 文件已完成 macOS 端静态 IWYU/UHT 结构审查、括号匹配、参数契约对齐与理论指令预算分析（`[VERIFIED ON MAC - STATIC]`）。所有 UE 5.5 材质编译、DXC/SPIR-V 反汇编、Material Stats 实测指令数、`-nohmd` 桌面渲染验证及 PICO 4 Ultra 72/90 Hz 真机帧时/光学评测均如实标注为 **`[PENDING WINDOWS SHADER COMPILE]`**、**`[PENDING WINDOWS EXECUTION]`** 或 **`[PENDING HEADSET TEST]`**，绝不捏造任何编译结果或实测 FPS。

---

## 1. 空间视觉特效架构与核心交付物（Spatial VFX Architecture）

*FARSIDE DRIFT* 的空间视觉反馈体系由 **1 套纯标准引擎模块驱动的 UE 5.5 C++ 组件** 与 **2 份零纹理采样、面向移动 Vulkan 的 HLSL 着色器节点文件** 构成，覆盖座舱三联空间窗口、月面 EVA 腕部全息终端、太空邮箱信号反馈以及全流程 VR 防晕动症动态舒适度渐晕：

| 交付文件 | 职责与目标管线 | 依赖范围 | 验证状态 |
| :--- | :--- | :--- | :--- |
| `ue_upgrade/Source/FarsideDriftCore/Public/FarsideVisualFXComponent.h` | `UFarsideVisualFXComponent` (`UActorComponent`)、参数常量命名空间 `FarsideVisualFXParams`、`EFarsideVignettePreset`、`FFarsideVisualFXState` | 仅标准 UE 5.5 模块（`Core`, `CoreUObject`, `Engine`） | `[VERIFIED ON MAC - STATIC]` / `[PENDING WINDOWS EXECUTION]` |
| `ue_upgrade/Source/FarsideDriftCore/Private/FarsideVisualFXComponent.cpp` | 非对称平滑 VR 舒适度渐晕、全息 HUD 参数插值（信号健康度 / 黑障脉冲 / Amber→Cyan 中继锁相 / T+1.28 s 光载波）、零崩溃空安全 `UMaterialInstanceDynamic` 绑定与生命周期清理 | `FarsideDriftCore` (`LogFarsideDrift`, `FarsideDriftTypes.h`, `FarsideDriftGameInstance.h`) | `[VERIFIED ON MAC - STATIC]` / `[PENDING WINDOWS EXECUTION]` |
| `ue_upgrade/Shaders/FarsideHologramHUD.usf` | 复古 Apollo/ISS 三角波 CRT 扫描线 + 零额外采样解析色差边缘 + FP16 安全 IGN 月背黑障噪点 + T+1.28 s 发射载波扫带（`0 TEX`、`0 SFU`、`< 15` 向量 ALU 预算） | UE 5.5 Custom Material Expression / Material Function | `[PENDING WINDOWS SHADER COMPILE]` |
| `ue_upgrade/Shaders/FarsideComfortVignette.usf` | $C^1$ 连续 `smoothstep` 径向防晕隧道 + 梯度窗控 8-bit IGN 微抖动（零色带、中心清晰区精确 `0.0`），原生双路径支持 `r.MobileHDR=False` 立体面罩四边面与 Win64 后处理混合材质 | UE 5.5 Custom Material Expression / Material Function | `[PENDING WINDOWS SHADER COMPILE]` |

### 1.1 运行时数据流与双路径渲染架构

```mermaid
flowchart TD
    GI["UFarsideDriftGameInstance<br/>(MissionPhase / RelayStates / MailboxReply)"] -->|Dynamic Delegates| VFX["UFarsideVisualFXComponent<br/>(FARSIDEDRIFTCORE_API)"]
    Cockpit["AFarsideCockpitPawn / AFarsideEVACharacter<br/>(AngularSpeed / ThrustImpulse / TelemetrySnapshot)"] -->|UpdateComfortVignette & ApplyTelemetrySnapshot| VFX

    VFX -->|"PostProcessSettings.VignetteIntensity<br/>(Always-safe Fallback)"| Cam["UCameraComponent"]
    VFX -->|"MD_PostProcess Blendable<br/>(Win64 DX12 / MobileHDR=True)"| VigPP["M_FarsideComfortVignette_PP<br/>(FarsideComfortVignette.usf Path B)"]
    VFX -->|"Translucent Unlit Stereo Quad<br/>(PICO 4 Ultra r.MobileHDR=False + 4x MSAA)"| VigVisor["M_FarsideComfortVignette_Visor<br/>(FarsideComfortVignette.usf Path A)"]
    VFX -->|"GC-Tracked HologramMIDs<br/>(Graceful BasicShapeMaterial Fallback)"| Holo["M_FarsideHologramHUD<br/>(FarsideHologramHUD.usf)"]
```

### 1.2 C++ ↔ Shader 参数契约表（`namespace FarsideVisualFXParams`）

> **UE 5.5 跨平台静态初始化安全规范**：`FarsideVisualFXParams` 内全部参数名采用 `inline constexpr const TCHAR*` 字面量定义，并在 `.cpp` 推送函数中通过局部 `static const FName` 懒加载构造，杜绝在引擎 `FName` 池初始化前发生静态构造崩溃（Win64 MSVC 与 Android NDK Clang 均安全）。

| 参数名（精确 `FName`） | 类型 | 数值范围 | 驱动来源（C++） | 对应着色器 / 缺失回退行为 |
| :--- | :---: | :---: | :--- | :--- |
| `SignalHealth` | Scalar | `[0.0, 1.0]` | `TargetSignalHealth` 平滑插值（`SignalInterpSpeed = 4.0`） | `FarsideHologramHUD.usf` 整体信号增益 `0.55..1.0` |
| `BlackoutStatic` | Scalar | `[0.0, 1.0]` | `1 - SignalHealth` 基础底噪 + 月背黑障双谐波脉冲叠加 | `FarsideHologramHUD.usf` IGN 静电噪点混合权重 |
| `RelayLockAlpha` | Scalar | `[0.0, 1.0]` | 在线中继占比 `OnlineCount / 3`（`RelayLockInterpSpeed = 2.6`） | 驱动 CPU 端 HSV 色彩插值（Amber → Green-Teal → Cyan），同时暴露给材质扩展 |
| `TransmitPulse` | Scalar | `[0.0, 1.0]` | `TriggerTransmitPulse(1.28f)` 上升沿+谐波衰减包络 | `FarsideHologramHUD.usf` 光载波扫带亮度与不透明度脉冲 |
| `TransmitWavePhase` | Scalar | `[0.0, 1.0]` | `TransmitPulseElapsed / 1.28f` 线性推进相位 | `FarsideHologramHUD.usf` 沿 `UV.y` 扫过的光载波扫描线位置 |
| `AlertIntensity` | Scalar | `[0.0, 1.0]` | 失事重试 / 低燃料 (`<15%`) / 超速降落 (`>4.5 m/s`) 告警 | 混合告警红频闪并写入材质供边框闪烁扩展 |
| `ScanlineDensity` | Scalar | `[32, 512]`（默认 `180`） | 组件可调参数 `ScanlineDensity` | `FarsideHologramHUD.usf` 垂直扫描线密度 |
| `ChromaticEdgeStrength` | Scalar | `[0.0, 1.0]`（默认 `0.35`） | 组件可调参数 `ChromaticEdgeStrength` | `FarsideHologramHUD.usf` 边缘解析色散强度 |
| `HudTintColor` | Vector (Linear) | Linear RGB | CPU 端 `FLinearColor::LerpUsingHSV`（Amber→Cyan→AlertRed） | `FarsideHologramHUD.usf` 主发光色调（免去像素端每像素 HSV 计算） |
| `Color` | Vector (Linear) | Linear RGB | `HudTintColor * (0.08 + 0.14 * TransmitPulse)`（可选开关） | **优雅回退**：当自定义全息材质尚未赋予、网格仍使用 `/Engine/BasicShapes/BasicShapeMaterial` 时仍能呈现深空暗色状态指示，零报错 |
| `VignetteIntensity` | Scalar | `[0.0, 0.85]` | `UpdateComfortVignette` 非对称平滑结果 × 舒适度预设倍率 | 同步写入 `UCameraComponent::PostProcessSettings.VignetteIntensity` 与 `FarsideComfortVignette.usf` |
| `VignetteInnerRadius` | Scalar | `[0.34, 0.78]` | 随 `ComfortVignetteIntensity / MaxVignetteIntensity` 线性收缩 | `FarsideComfortVignette.usf` 中心完全清晰视锥内径 |
| `VignetteOuterRadius` | Scalar | `[0.58, 1.02]` | `VignetteInnerRadius + max(VignetteFeatherWidth, 0.05)` | `FarsideComfortVignette.usf` 周边全暗外径 |
| `VignetteAspectRatio` | Scalar | `[0.5, 3.0]`（默认 `1.0`） | VR 单眼 2160×2160 为 `1.0`；16:9 桌面预览可设 `1.778` | `FarsideComfortVignette.usf` X 轴圆度补偿 |
| `VignetteColor` | Vector (Linear) | 默认 `(0.008, 0.012, 0.020)` | 对应 sRGB `#0B1118` 深空墨蓝，避免纯黑死压 | `FarsideComfortVignette.usf` 隧道填充色 |

### 1.3 空指针防护与 30 分钟压测 GC 生命周期保障

1. **零硬编码 `/Game/...` 资产路径**：`OptionalHologramBaseMaterial` 与 `OptionalComfortVignetteMaterial` 均为 `UPROPERTY(EditAnywhere)` `TObjectPtr<UMaterialInterface>`，默认 `nullptr`。未赋值时绝不触发 cook 缺失资产报错，自动退化至 `UCameraComponent::PostProcessSettings.VignetteIntensity` 与原生网格材质。
2. **GC 强引用追踪**：所有运行时创建的 `UMaterialInstanceDynamic` 均存放于 `UPROPERTY(Transient)` 的 `HologramMIDs` 数组与 `ComfortVignetteMID` 成员中，杜绝 30 分钟 `UFarsideSoakTestSubsystem` 压测期间 GC 误回收导致悬垂指针；同时在每次 `PushHologramOutputs()` 中反向遍历 `IsValid(MID)` 并通过 `RemoveAtSwap(Index, 1, EAllowShrinking::No)` 自动清理已销毁图元的失效条目。
3. **材质域安全校验与防双重渐晕叠加（MaterialDomain Guard & Anti-Double-Vignette）**：`BindComfortVignetteMaterial()` 通过 `VignetteBaseMaterial->GetMaterial()->MaterialDomain == MD_PostProcess` 精确区分后处理域与表面透明域，绝不将 `MD_Surface` 材质误注入 `WeightedBlendables`，并持久化记录 `bAllowCameraPostProcessBlendable` 偏好；当自定义渐晕材质处于激活态（PostProcess Blendable 或 Stereo Visor Quad）时，`PushVignetteOutputs()` 自动将相机原生 `PostProcessSettings.VignetteIntensity` 置 `0.0f`，杜绝双重渐晕叠加，而自定义材质未绑定时自动无缝回退至相机原生渐晕。此外，`TickComponent()` 在无外部显式更新帧时同时监测 `TransientSnapTurnPulse > 0` 与残余 `ComfortVignetteIntensity > 0`，确保 EVA 瞬转脉冲结束后视野隧道 100% 缓释归零、绝不滞留锁死。
4. **`EndPlay` 彻底解绑**：析构退出时自动调用 `UnsubscribeFromGameInstance()` 移除 3 组 `UFarsideDriftGameInstance` 动态委托、将相机 `VignetteIntensity` 归零、调用 `RemoveBlendable()` 卸载后处理混合项并清空全部 MID 引用，保证关卡切换与重复 PIE 零泄漏。

---

## 2. 着色器与运行时动力学数学规范（Shader & Dynamics Math Specification）

### 2.1 动态 VR 舒适度渐晕动力学（`UFarsideVisualFXComponent::UpdateComfortVignette`）

为防止 6-DOF 失重飞行与 1/6G 月面转向引发视觉-前庭冲突（VAC / Cybersickness），组件结合角速度 $|\omega|$（deg/s）、归一化推力冲量 $u_{\text{thrust}} \in [0, 1]$ 与 30° 瞬转瞬态脉冲 $p_{\text{snap}} \in [0, 1]$ 计算目标渐晕强度：

$$
v_{\text{raw}} = \max\!\left( w_{\omega} \cdot \operatorname{clamp}\!\left(\frac{|\omega|}{\omega_{\text{ref}}}, 0, 1\right),\; w_{T} \cdot \operatorname{clamp}(u_{\text{thrust}}, 0, 1),\; p_{\text{snap}} \right)
$$

$$
v_{\text{target}} = \operatorname{clamp}\!\left(v_{\text{raw}} \cdot s_{\text{preset}},\; 0,\; v_{\max}\right)
$$

其中默认标定参数与 `AFarsideCockpitPawn` 保持严格对齐：$\omega_{\text{ref}} = 65.0^\circ/\text{s}$、$w_{\omega} = 0.85$、$w_T = 0.35$、$v_{\max} = 0.85$；4 档舒适度预设倍率 $s_{\text{preset}} \in \{0.0,\; 0.55,\; 1.00,\; 1.35\}$（对应 `Off` / `Subtle` / `Balanced` / `Strong`）。

**非对称帧率无关阻尼平滑（匹配《游戏设计圣经》§6 舒适度规范）**：

- 当 $v_{\text{target}} \ge v(t)$（起旋/点火加速阶段）：采用快响应启动速率 $k_{\text{attack}} = 8.33\text{ s}^{-1}$（时间常数 $\tau_{\text{attack}} \approx 120\text{ ms}$），第一时间收束周边视觉光流。
- 当 $v_{\text{target}} < v(t)$（稳态恢复阶段）：采用柔缓回退速率 $k_{\text{release}} = 3.85\text{ s}^{-1}$（时间常数 $\tau_{\text{release}} \approx 260\text{ ms}$），避免画面生硬闪亮回弹。
- 静止归零截断：当 $v_{\text{target}} \le 10^{-4}$ 且 $v(t) < 0.001$ 时强制归零为精确 `0.0`，确保静止注视仪表时中心及边缘无残余灰度衰减。

隧道内径与外径随归一化渐晕度 $\eta = v(t) / v_{\max} \in [0, 1]$ 连续收缩：

$$
R_{\text{inner}} = \operatorname{lerp}(0.78,\; 0.34,\; \eta), \qquad R_{\text{outer}} = R_{\text{inner}} + \max(W_{\text{feather}},\; 0.05)
$$

### 2.2 零色带径向渐晕着色器数学（`FarsideComfortVignette.usf`）

在 PICO 4 Ultra 双眼 2160×2160 LCD 面板的暗场渐变区（`#0B1118` 周边过渡带），标准 `smoothstep` 直接量化至 8-bit sRGB 会形成肉眼可见的同心等高线色带（Mach Banding），反而在余光中制造闪烁干扰。`FarsideComfortVignette.usf` 采用 **梯度窗控 IGN 微抖动** 彻底消除色带：

1. **纵横比校正径向距离**：
   $$
   \mathbf{c} = (2\mathbf{u} - \mathbf{1}) \odot (\text{AspectRatio},\; 1), \qquad r = \|\mathbf{c}\|_2
   $$
2. **$C^1$ 连续防退化 `smoothstep` 遮罩**：
   $$
   R_{\text{outer,safe}} = \max(R_{\text{outer}},\; R_{\text{inner}} + 0.001), \qquad m = \operatorname{smoothstep}(R_{\text{inner}},\; R_{\text{outer,safe}},\; r)
   $$
3. **无纹理屏幕空间 Jimenez Interleaved Gradient Noise（IGN）**：
   $$
   g(\mathbf{p}_{\text{px}}) = \operatorname{frac}\!\Big(52.9829189 \cdot \operatorname{frac}\big(\mathbf{p}_{\text{px}} \cdot (0.06711056,\; 0.00583715)\big)\Big)
   $$
4. **抛物线梯度窗控微抖动（严格零静止噪点保证）**：
   $$
   W_{\text{grad}}(m) = 4\,m\,(1 - m) \in [0, 1]
   $$
   $$
   \alpha = \operatorname{saturate}\!\left( \left( m + (g - 0.5) \cdot \frac{1.5}{255.0} \cdot W_{\text{grad}}(m) \right) \cdot \operatorname{saturate}(I_{\text{vignette}}) \right)
   $$

**数学性质验证**：
- 当像素位于中心清晰视锥（$r \le R_{\text{inner}} \Rightarrow m = 0$）：$W_{\text{grad}}(0) = 0 \Rightarrow \alpha \equiv 0.0$，中心画面 **0% 噪点、0% 亮度损失**。
- 当像素位于周边全暗区域（$r \ge R_{\text{outer}} \Rightarrow m = 1$）：$W_{\text{grad}}(1) = 0 \Rightarrow \alpha = I_{\text{vignette}}$，周边无抖动颗粒闪烁。
- 当像素处于最易产生 8-bit 色带的羽化中段（$m = 0.5$）：$W_{\text{grad}}(0.5) = 1.0$，注入 $\pm 0.75\text{ LSB}$ 高频蓝噪风格抖动，将同心色带完全打散为视觉不可察觉的平滑过渡。

### 2.3 复古全息 HUD 着色器数学（`FarsideHologramHUD.usf`）

为兼顾《登月第一人 / Apollo》实拍航空仪表质感与 PICO 4 Ultra 移动端 72/90 Hz 极限能效，`FarsideHologramHUD.usf` 全面规避纹理采样与 `sin/cos/pow` 特殊函数单元（SFU）指令：

1. **零 SFU 三角波 CRT 扫描线**：
   $$
   S(v) = 1.0 - 0.28 \cdot \left|\operatorname{frac}(v \cdot D_{\text{scan}}) - 0.5\right| \in [0.86,\; 1.00]
   $$
   - 相比传统 `0.5 + 0.5 * sin(v * D * 2π)`，省去高延迟 SFU `sin` 运算；幅度限制在 `[0.86, 1.00]` 保障 VR 空间仪表文字（≥26 dmm）高对比可读，不引起高频闪烁。
   - 默认密度 `ScanlineDensity = 180.0`，在座舱面板视距 `1.25–1.30 m`、宽 `0.58–0.68 m` 下每条扫描线覆盖约 2.5–3.2 物理像素（配合 4x MSAA 有效抑制 Moiré 干涉条纹）。
2. **代数折叠零采样解析色差边缘（Zero-Tap Chromatic Edge Fringing）**：
   $$
   \mathbf{q} = \sqrt{2}\,\mathbf{u} - \frac{\sqrt{2}}{2}\mathbf{1}, \qquad e = \operatorname{saturate}(\mathbf{q} \cdot \mathbf{q}) \cdot K_{\text{chroma}}
   $$
   $$
   \mathbf{C}_{\text{chroma}} = \mathbf{1} + e \cdot (0.42,\; -0.06,\; 0.34)
   $$
   - 利用恒等式 $\|\sqrt{2}(\mathbf{u} - 0.5)\|^2 = 2\|\mathbf{u} - 0.5\|^2$ 将减法与乘 2 折叠为单条 `FMA2` 指令。
   - 绿色通道偏移极小（`-0.06`）以保留人眼最敏感的亮度清晰度锚点，仅在面板四角及外框边缘呈现微弱的琥珀红/青蓝光学镜头色散感，无需 3 次重复采样屏幕或文本纹理。
3. **FP16 / 30 分钟压测防溢出的月背黑障静态噪点**：
   $$
   \mathbf{g}_{\text{cell}} = \lfloor \mathbf{u} \odot (160, 96) \rfloor, \qquad \phi_t = \operatorname{frac}(t \cdot 4.45)
   $$
   $$
   N(\mathbf{u}, t) = \operatorname{frac}\!\Big(52.9829189 \cdot \operatorname{frac}\big(\mathbf{g}_{\text{cell}} \cdot (0.06711056,\; 0.00583715) + \phi_t\big)\Big)
   $$
   - **移动端长时压测防退化关键点**：常规 `sin(Time * 43758.5453)` 在移动端 FP16（`mediump`）且连续运行超过 10 分钟（$t > 600\text{ s}$）时会严重丧失小数精度导致噪点冻结成条纹。本式先将时间折返至 $\phi_t \in [0, 1)$，并利用点积线性性将时间相位在 `dot` 后以标量加法融入，同时将坐标量化为 `160×96` 虚拟 CRT 像素格，既还原 Apollo 遥测屏颗粒感，又保证 30 分钟连续压测零精度退化。
4. **T+1.28 s 地月单程光行时光载波脉冲（Optical Carrier Sweep）**：
   - 物理锚点：地月平均距离 $384{,}400\text{ km}$，真空光速 $c = 299{,}792.458\text{ km/s}$，单程光行时 $T_{\text{1-way}} \approx 1.282\text{ s}$（对应 `FarsideVisualFXParams::OneWayLightDelaySeconds = 1.28f`；经 L2 Halo 中继往返太空邮箱总延迟为 `FarsideConstants::MailboxLightDelaySeconds = 4.2f`）。
   - CPU 侧包络（每次中继锁相成功或太空邮箱发送/收信时由 `TriggerTransmitPulse(1.28f)` 触发，归一化相位 $\tau \in [0, 1)$）：
     $$
     E_{\text{tx}}(\tau) = \operatorname{clamp}\!\left(\frac{\tau}{0.12}, 0, 1\right) \cdot (1 - \tau)^{1.65} \cdot \big(0.85 + 0.15\sin(6\pi\tau)\big)
     $$
   - GPU 侧沿面板垂直方向扫过的光学载波带：
     $$
     B_{\text{tx}}(v) = \operatorname{saturate}\!\big(1.0 - 8.0 \cdot |v - \tau|\big) \cdot E_{\text{tx}}(\tau)
     $$
5. **Amber → Cyan 中继锁相色彩语义表**：

| 任务/中继状态 | `RelayLockAlpha` | Linear RGB (`HudTintColor`) | 近似 sRGB Hex | 视觉语义 |
| :--- | :---: | :---: | :---: | :--- |
| 月背黑障 / 0/3 中继离线 | `0.00` | `(1.000, 0.440, 0.060)` | `#FFB443` | 复古 Apollo 琥珀橙（失联警戒） |
| 1/3 – 2/3 中继校准锁相中 | `0.33 – 0.67` | HSV 弧线插值过渡（黄绿→翠青） | `#9FE655` → `#3BEBA6` | 正在通过 L2 轨道捕获载波 |
| 3/3 中继在线 / 太空邮箱联通 | `1.00` | `(0.060, 0.800, 1.000)` | `#45E7FF` | L2 Halo 稳定锁定月面遥测青蓝 |
| 船体失事 (`CrashRetry`) / 临界超速 | 告警叠加 | 混合 `(1.000, 0.045, 0.030)` | `#FF3B30` | 临界告警红（受控频闪，避免纯白眩光） |

---

## 3. Vulkan 移动端 ALU / 指令预算分析（PICO 4 Ultra / Snapdragon XR2+ Gen 2）

> **诚实标注**：下表为基于 HLSL 源码的 **静态解析向量 ALU / 采样操作预算估算**（UE 5.5 Material Compiler 自动将 Uniform 表达式提升至 Preshader 后）。真实 SPIR-V 字节码与 Adreno 离线编译器 / UE Material Stats 指令数当前为 **`[PENDING WINDOWS SHADER COMPILE]`**。

### 3.1 `FarsideHologramHUD.usf`（`FarsideEvaluateHologramRGB` 核心热路径与 `FarsideEvaluateHologramHUD` RGBA 封装）

| 阶段 | 核心 HLSL 表达式 | 静态向量 ALU 估算 | 纹理采样 (`TEX`) | 特殊函数 (`SFU`) | 分支 (`BR`) |
| :--- | :--- | :---: | :---: | :---: | :---: |
| Uniform Preshader（每 Draw 1 次） | `signalGain`, `staticGain`, `timePhase` | 0（CPU Preshader 提升） | 0 | 0 | 0 |
| CRT 三角波扫描线 | `frac(UV.y * ScanlineDensity)` + `1 - 0.28 * abs(x - 0.5)` | 3–4 | 0 | 0 | 0 |
| 零采样解析色差边缘 | `UV * 1.4142 - 0.7071` + `saturate(dot) * K` + `1 + e * vec3` | 3–4 | 0 | 0 | 0 |
| FP16 安全 IGN 黑障噪点 | `floor(UV * (160,96))` + `frac(52.98 * frac(dot + tPhase))` | 4 | 0 | 0 | 0 |
| T+1.28 s 载波扫带 | `saturate(1 - abs(UV.y - phase) * 8) * txPulse` | 2 | 0 | 0 | 0 |
| 亮度合成与着色输出 | `saturate(g*scan + (ign-0.5)*s + tx*0.55)` + `tint * chroma * luma` | 2 | 0 | 0 | 0 |
| **热路径合计（估算）** | **核心 RGB 路径（含 4 项完整空间视觉特征）** | **14 向量 ALU（< 15 预算红线）** | **0 TEX** | **0 SFU** | **0 BR** |

### 3.2 `FarsideComfortVignette.usf`（`FarsideEvaluateComfortVignetteMask` 遮罩核心及 `FarsideEvaluateComfortVignetteVisorRGBA` / `FarsideApplyComfortVignettePostProcess` 双路径封装）

| 阶段 | 核心 HLSL 表达式 | 静态向量 ALU 估算 | 纹理采样 (`TEX`) | 特殊函数 (`SFU`) | 分支 (`BR`) |
| :--- | :--- | :---: | :---: | :---: | :---: |
| 纵横比归一化径向距离 | `(UV * 2 - 1) * (Aspect, 1)` + `length(centered)` | 3 | 0 | 1 (`rsqrt`) | 0 |
| 防退化 `smoothstep` | `max(Outer, Inner + 0.001)` + `smoothstep(In, Out, r)` | 4 | 0 | 0 | 0 |
| 屏幕空间 IGN 噪声 | `frac(52.9829 * frac(dot(SvPos, k)))` | 3 | 0 | 0 | 0 |
| 抛物线窗控微抖动与输出 | `4 * m * (1 - m)` + `(ign - 0.5) * (1.5/255) * w` + `saturate(d * I)` | 4 | 0 | 0 | 0 |
| **热路径合计（估算）** | **Path A 立体面罩四边面 / Path B 后处理遮罩** | **14 向量 ALU（< 15 预算红线）** | **0 TEX** | **1 SFU** | **0 BR** |

### 3.3 PICO 4 Ultra 72 Hz / 90 Hz 帧时间预算定位

- **72 Hz 最低合格线**：整帧渲染预算 `13.89 ms`（CPU + GPU + OpenXR 合成器）。
- **90 Hz 旗舰流畅线**：整帧渲染预算 `11.11 ms`。
- **为何“0 纹理 + 0 后处理拷贝 + <15 ALU”对 Adreno / XR2+ Gen 2 至关重要**：
  1. 在 PICO 4 Ultra 单眼 `2160×2160`（双眼合计 `9.33M` 像素，开启 4x MSAA 与 FFR 后仍属极高像素吞吐）的 Tile-Based Rendering（TBDR / GMEM）架构下，**带宽与 GMEM Resolve 开销远大于少量 FMA 算术指令**。
  2. 全息面板仅覆盖座舱三联窗与 EVA 腕表局部屏幕占比（约 10–18% 视口面积），`0 TEX` + `0 SFU` 使其几乎完全隐没在管线算术槽位中。
  3. 舒适度渐晕采用 **Path A 立体面罩四边面** 时直接在主 Forward MSAA Render Pass 内以纯 Alpha Blend 叠画完成，**彻底免除全屏 `SceneColor` Resolve 与二次 PostProcess Render Pass**，且当 `VignetteIntensity == 0` 时可通过外层组件可见性或材质透明度提前剔除（进一步将静止期填充开销降至 `0`）。

---

## 4. PICO 4 Ultra Forward Shading + 4x MSAA 集成指南

### 4.1 关键渲染差异预警：`r.MobileHDR=False` 与双路径渐晕策略

查阅 `ue_upgrade/Config/Android_OpenXR_Overrides.ini` 可知，PICO 4 Ultra 独立头显管线采用极限流畅的 **Mobile Forward + LDR + 4x MSAA + Mobile Multi-View** 配置：

```ini
[/Script/Engine.RendererSettings]
r.MobileHDR=False
vr.MobileMultiView=True
vr.InstancedStereo=True
r.Mobile.AntiAliasing=2
r.MSAACount=4
r.ShaderPipelineCache.Enabled=1
```

> [!IMPORTANT]
> **UE 5.5 移动端渲染红线**：当 `r.MobileHDR=False` 时，UE 5.5 Mobile Forward 渲染器会**关闭全屏 HDR Post-Process Tonemapper 管线**——这意味着 `Material Domain = Post Process` 混合材质与部分依赖 HDR Tonemapper 的 `PostProcessSettings` 参数在 Android LDR 模式下**不会执行**！

为此，*FARSIDE DRIFT* 在 `UFarsideVisualFXComponent` 与 `FarsideComfortVignette.usf` 中内置了**自动感知 MaterialDomain 的双路径集成方案**：

| 目标平台 / 渲染模式 | 推荐渐晕渲染路径 | 材质配置要求 | 绑定调用方式 |
| :--- | :--- | :--- | :--- |
| **PICO 4 Ultra Standalone** (`Android ARM64 Vulkan`, `r.MobileHDR=False`, `4x MSAA`, `MobileMultiView=True`) | **Path A：头部锁定立体面罩四边面** (`M_FarsideComfortVignette_Visor`) | `Material Domain: Surface`<br>`Blend Mode: Translucent`<br>`Shading Model: Unlit`<br>`Disable Depth Test: True`<br>`Two Sided: False`<br>挂接于 `CockpitCamera` / `EVACamera` 前方 `~22 cm` 的全视野平面（禁用碰撞与投射阴影） | `VisualFX->BindComfortVignetteMaterial(VisorMat, VisorQuadMesh, 0, false);` |
| **Win64 Desktop / PCVR** (`DX12`, Deferred/Forward HDR) 或 Android `r.MobileHDR=True` | **Path B：相机后处理混合材质** (`M_FarsideComfortVignette_PP`) + 原生 `PostProcessSettings.VignetteIntensity` 回退 | `Material Domain: Post Process`<br>`Blendable Location: After Tonemapping`<br>`SceneTexture:PostProcessInput0` 接入 `SceneColor` | `VisualFX->BindComfortVignetteMaterial(PostProcessMat, nullptr, 0, true);` |
| **无自定义材质资产（早期验证/原型回退）** | **原生相机 `PostProcessSettings.VignetteIntensity`** | 无需任何 `.uasset` 材质资产，零空指针崩溃 | `OptionalComfortVignetteMaterial = nullptr`（自动静默回退并输出一次性 `LogFarsideDrift` 提示） |

### 4.2 UE 5.5 Material Function 搭建步骤（Windows 编辑器实操清单）

> 以下步骤须在 Windows UE 5.5 编辑器（`G:\PICO_Moon_2026\FarsideDrift\SpaceVR.uproject`）内执行，当前状态为 **`[PENDING WINDOWS SHADER COMPILE]`**。

#### A. 构建 `MF_FarsideHologramHUD` 与 `M_FarsideHologramHUD`
1. 在 `/Game/FarsideDrift/Materials/` 创建 Material Function `MF_FarsideHologramHUD`（或在主材质 `M_FarsideHologramHUD` 中直接放置 `Custom` 节点）。
2. 材质基础属性设置（严格适配 PICO 4 Ultra 4x MSAA Forward）：
   - `Material Domain`: **Surface**
   - `Blend Mode`: **Translucent**（需透明暗色玻璃底板）或 **Opaque**（若纯背板面板，性能更优）
   - `Shading Model`: **Unlit**（跳过全部动态光照/IBL 采样，最省移动端 ALU 与寄存器）
   - `Used with Static Lighting`: `False`；`Cast Shadow`: `False`（在网格组件侧关闭）
   - 勾选 `Fully Rough = True`（防止移动端生成多余环境反射指令）
3. 添加 `Custom` 节点，复制 `ue_upgrade/Shaders/FarsideHologramHUD.usf` 尾部注释中的 **Option B（独立内联代码）** 或配置 Virtual Shader Directory 后使用 **Option A（`#include "/Project/FarsideHologramHUD.usf"`）**。
4. 创建与 `FarsideVisualFXParams` 完全同名的 `ScalarParameter` / `VectorParameter` 节点并接入 Custom 节点输入端：
   - `SignalHealth` (`0.0`)、`BlackoutStatic` (`0.75`)、`TransmitPulse` (`0.0`)、`TransmitWavePhase` (`0.0`)、`ScanlineDensity` (`180.0`)、`ChromaticEdgeStrength` (`0.35`)、`BaseOpacity` (`0.84`)、`HudTintColor` (`(1.0, 0.44, 0.06, 1.0)`)。
   - `UV` 接 `TextureCoordinate[0]`，`Time` 接 `Time` 节点。
5. 将 Custom 节点 `float4` 输出拆分：`RGB -> Emissive Color`，`A -> Opacity`（Opaque 模式下仅连 `RGB`）。
6. 在 **Material Stats** 面板勾选 **Android Vulkan Mobile** 预览，核实：
   - Base Pass 像素着色器指令数处于移动端低预算区间，Texture Samplers = `0`。
   - 切换到 **Preview Rendering Level -> Android Vulkan** 验证 CRT 扫描线、黑障噪点与琥珀→青蓝过渡无 NaN/FP16 斑块。

#### B. 构建 `M_FarsideComfortVignette_Visor`（PICO 4 Ultra 主路径）与 `M_FarsideComfortVignette_PP`（Win64 路径）
1. **Path A (`M_FarsideComfortVignette_Visor`)**：
   - `Material Domain`: **Surface**；`Blend Mode`: **Translucent**；`Shading Model`: **Unlit**；`Translucency -> Disable Depth Test = True`；`Responsive AA = False`。
   - 复制 `FarsideComfortVignette.usf` 尾部 **Path A** 内联 Custom 节点代码（直接使用 UE 5.5 内置 `Parameters.SvPosition.xy` 驱动 IGN 微抖动，无需额外连线）。
   - 接入同名参数：`VignetteInnerRadius` (`0.78`)、`VignetteOuterRadius` (`1.02`)、`VignetteIntensity` (`0.0`)、`VignetteAspectRatio` (`1.0`)、`VignetteColor` (`(0.008, 0.012, 0.020, 1.0)`)；`UV` 接 `TextureCoordinate[0]`。
   - `RGB -> Emissive Color`，`A -> Opacity`。
2. **Path B (`M_FarsideComfortVignette_PP`)**：
   - `Material Domain`: **Post Process**；`Blendable Location`: **After Tonemapping**。
   - 复制 `FarsideComfortVignette.usf` 尾部 **Path B** 内联 Custom 节点代码，接入 `SceneTexture:PostProcessInput0`（仅限 Win64 / `r.MobileHDR=True`）与 `ScreenPosition -> ViewportUV`。
   - `RGB -> Emissive Color`。
3. **C++ / Blueprint 一键接线示例**：
   ```cpp
   // 在 AFarsideCockpitPawn 或 Blueprint BeginPlay 中安全绑定（资产未赋值时自动优雅回退）：
   VisualFX->BindTargetCamera(CockpitCamera);
   VisualFX->BindHologramPrimitive(LeftPanelBacking, 0);
   VisualFX->BindHologramPrimitive(CenterPanelBacking, 0);
   VisualFX->BindHologramPrimitive(RightPanelBacking, 0);
   VisualFX->BindComfortVignetteMaterial(
       VisualFX->OptionalComfortVignetteMaterial,
       OptionalStereoVisorQuadMesh,
       0,
       /*bAttachAsCameraPostProcessBlendable=*/ true);
   ```

### 4.3 Vulkan PSO 预缓存与 4x MSAA 可读性护栏

1. **PSO 零首帧卡顿**：由于本套两份着色器均为无光照、零纹理、极简材质域（`Unlit` + 零 `StaticSwitch` 排列爆炸），在 `Android_OpenXR_Overrides.ini` 已启用的 `r.ShaderPipelineCache.Enabled=1` 与 `r.Vulkan.PipelineCacheLoadCvar=1` 下仅产生极少量 Vulkan Graphics Pipeline State Objects，避免首次进入月背黑障或首次触发 T+1.28 s 脉冲时发生编译掉帧。
2. **4x MSAA 空间界面清晰度规范**：
   - 严禁对座舱全息背板启用 TAA/TSR 运动模糊（已在 INI 关闭 `r.DefaultFeature.MotionBlur=False`、`r.Mobile.AntiAliasing=2` MSAA）。
   - 全息背板不透明度保持 `0.84`（深空底板 `#0B1118`），避免纯白高发光溢色引起 PICO 4 Ultra 光学透镜眩光（God-Rays）与边缘锯齿闪烁。

---

## 5. 诚实验证状态矩阵（Honest Verification Status Matrix）

| 验证维度 | 具体验证项 | 当前状态 | 实测结论 / 备注 |
| :--- | :--- | :---: | :--- |
| **Mac 静态审计** | `FarsideVisualFXComponent.h` 中 `.generated.h` 为最后一行 `#include`，严格导出 `FARSIDEDRIFTCORE_API`，复用 `LogFarsideDrift` 与 `FarsideDriftTypes.h` 枚举 | `[VERIFIED ON MAC - STATIC]` | 静态检查通过；无静态初始化 `FName`，无 Win64 专有头文件 |
| **Mac 静态审计** | `FarsideVisualFXComponent.cpp` 空安全与 GC 生命周期核查（`TObjectPtr` + `Transient`、`MaterialDomain` 域校验、`EndPlay` 解绑委托与 blendable） | `[VERIFIED ON MAC - STATIC]` | 静态检查通过；可选材质全空时零崩溃回退 |
| **Mac 静态审计** | `FarsideHologramHUD.usf` & `FarsideComfortVignette.usf` 语法平衡、`#ifndef` 保护、参数名与 `FarsideVisualFXParams` 100% 对齐、`0 TEX` / `<15` 静态向量 ALU 预算复核 | `[VERIFIED ON MAC - STATIC]` | 静态分析通过；具体 SPIR-V/DXIL 指令数待 Windows 编译实测 |
| **Windows 着色器编译** | UE 5.5 Material Editor 构建 `M_FarsideHologramHUD` / `M_FarsideComfortVignette_*`，分别以 **DXC SM6 (Win64)** 与 **Vulkan Mobile SPIR-V (Android ARM64)** 完成 0 错误编译，并记录真实 Material Stats 指令数 | `[PENDING WINDOWS SHADER COMPILE]` | 需在 Windows 工作站 UE 5.5 环境运行 |
| **Windows C++ 构建** | `03_build_win64_and_pico_apk.ps1` 编译包含 `FarsideVisualFXComponent` 的 `FarsideDriftCore`（Win64 + Android ARM64 双目标 0 告警/0 错误） | `[PENDING WINDOWS EXECUTION]` | 需在 Windows MSVC + Android NDK 环境运行 |
| **桌面 `-nohmd` 运行与 30 分钟压测** | 验证 Amber→Cyan 过渡、T+1.28 s 光载波扫带、黑障脉冲、动态舒适度渐晕及 30 分钟连续运行内存/MID 零泄漏 | `[PENDING WINDOWS EXECUTION]` | 需在打包 Win64 构建上运行 `04_run_30min_soak_test.ps1` |
| **PICO 4 Ultra 真机评测** | 实测 `r.MobileHDR=False` + 4x MSAA + Mobile Multi-View 下 Path A 立体面罩零色带表现、CRT 扫描线无 Moiré 闪烁、72/90 Hz 实机 GPU 帧时与运动舒适度 | `[PENDING HEADSET TEST]` | 需在 PICO 4 Ultra（PICO OS 6）真机上使用 OVR/PICO Metrics 与 RenderDoc/Snapdragon Profiler 实测 |
