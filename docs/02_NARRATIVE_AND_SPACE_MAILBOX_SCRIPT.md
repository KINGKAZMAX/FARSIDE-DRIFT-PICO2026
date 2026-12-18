# FARSIDE DRIFT — 全流程双语叙事、太空邮箱文案与空间音频脚本
## （Narrative, Space Mailbox Copy & Spatial Audio Cue Sheet）

> **文档版本**：v1.0（生产就绪版，兼容 UE 5.5 `StringTable` / `DataTable` 键名规范）  
> **适用作品**：**FARSIDE DRIFT**（PICO Space Program 2026 · 沉浸内容创作）  
> **语言规格**：全量中英双语对照（`ZH-CN` / `EN-US`），支持 VR 空间安全字幕区与双语切换  
> **诚信声明**：本脚本为 100% 原创硬科幻剧本，不涉及任何第三方受版权保护 IP；配音录制、MetaSounds 空间混音与真机声场校调均标注为 `[PENDING WINDOWS EXECUTION]` 或 `[PENDING HEADSET TEST]`。

---

## 1. 世界观设定、角色声线与 UE 5.5 本地化规范

### 1.1 任务设定档案

| 要素 | 中文设定 | English Designation |
| :--- | :--- | :--- |
| **任务代号** | 月神九号 · 深空中继巡检任务 | Mission `SELENE-09` — Farside Relay Maintenance |
| **载人着陆器** | 暮光四号（单人低轨着陆器） | Lander `DUSK-4` (Single-Seat Lunar Lander) |
| **玩家身份** | 林（单人巡检工程师，呼号：月背一号） | Lin (Solo Orbital Maintenance Engineer, Callsign: `FARSIDE-1`) |
| **机载航电 AI** | 维斯塔-7（模拟滤波航空合成女声） | `VESTA-7` (Onboard Avionics & Life-Support AI) |
| **地面首席通联** | 周岚博士（深空测控中心，呼号：家园台） | Dr. Zhou Lan (Deep Space Network Lead, Callsign: `HOME-BASE`) |
| **目标前哨站** | 艾特肯脊四号自动前哨站（月背高地，南纬 46.8°） | Outpost 04 `"Aitken-Ridge"` (Lunar Farside, 46.8° S) |
| **核心情感装置** | 太空邮箱（窄带激光 / L2 折返延迟信箱终端） | **SPACE MAILBOX** (Narrowband Optical / L2 Delay-Relay Terminal) |

### 1.2 声线与字幕显示规范（VR Comfort Subtitles）

- **`VESTA-7`（机载 AI）**：中性偏冷、咬字利落、带 1.2kHz–3.8kHz 航空带通滤波与微弱底噪；空间定位绑定于座舱中控扬声器或宇航服头盔内部单声道直传。
- **`HOME-BASE / 周岚`（地面控制）**：沉稳克制但饱含人性温度；Act 02 随月体遮挡叠加渐强白噪与频偏截断；Act 06 延迟回信采用高压缩深空解码声效后转为清晰温暖的人声。
- **`ARCHIVE / 前哨日志残声`**：沙哑磁带感，仅在检视月面证物或进入前哨核心舱时于局部声源触发。
- **VR 字幕安全规范**：单条字幕分 1–2 行，每行控制在 **≤ 22 个汉字** 或 **≤ 48 个英文字符**，锚定于座舱 Window C 下缘或玩家视线下方 `-14°` 柔和跟拍槽位，切换淡入淡出 `120ms`。

---

## 2. 七幕完整双语台词、字幕与 HUD 脚本（Acts 01–07）

### Act 01：轨道苏醒与座舱遥测（Orbital Wake & Cockpit Telemetry）

#### 1.1 座舱开机 HUD 滚动日志（Window C Boot Sequence）

| Key | 简体中文 HUD | English HUD |
| :--- | :--- | :--- |
| `HUD_A01_BOOT_01` | `[系统] 暮光四号休眠唤醒 · 轨道高度 112.4 KM` | `[SYS] DUSK-4 WAKE SEQUENCE · ORBIT ALT 112.4 KM` |
| `HUD_A01_BOOT_02` | `[校准] 请坐直或站稳，长按校准键对齐座舱视野` | `[CAL] HOLD RECENTER TO ALIGN COCKPIT EYE-LINE` |
| `HUD_A01_BOOT_03` | `[提示] 拨动中控主母线开关，唤醒三联空间全息窗` | `[TIP] TOGGLE MAIN BUS TO WAKE SPATIAL WINDOWS` |
| `HUD_A01_BOOT_04` | `[自检] 生命维持：正常 · 推进剂：64% · L2 链路：待建立` | `[CHK] LIFE SUPPORT: NOMINAL · PROP: 64% · L2 LINK: STANDBY` |
| `HUD_A01_WARN_01` | `[警告] 姿控陀螺 #2 温升异常 · 检测到残余偏航漂移` | `[WARN] RCS GYRO #2 THERMAL SPIKE · RESIDUAL YAW DRIFT` |

#### 1.2 Act 01 语音与字幕脚本

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 触发时机 |
| :--- | :--- | :--- | :--- | :--- |
| `ACT01_VO_001` | VESTA-7 | 休眠结束。欢迎回到近月轨道，月背一号。 | Hibernation ended. Welcome back to lunar orbit, Farside-1. | 玩家睁眼 / 画面淡入 |
| `ACT01_VO_002` | VESTA-7 | 距进入月球背面阴影区还有四分钟。请先拨动主母线开关，展开全息仪表窗。 | Four minutes to lunar farside shadow entry. Toggle the Main Bus to deploy spatial displays. | 校准完成后 |
| `ACT01_VO_003` | VESTA-7 | 左翼导航雷达、中控遥测、右翼档案窗已上线。你可以自由微调窗口角度。 | Left nav radar, center telemetry, and right archive online. Adjust panel angles as needed. | 三联空间窗展开完毕 |
| `ACT01_VO_004` | VESTA-7 | 警告：二号姿态陀螺轴承过热，自动稳定已脱机。飞船开始发生惯性偏航。 | Caution: Gyro unit two thermal overload. Auto-stabilizer offline. Inertial yaw drift detected. | 触发故障切入 Act 02 |

---

### Act 02：惯性漂移与月背黑障（Inertial Drift & Farside Comms Blackout）

#### 2.1 HUD 遥测与黑障倒计时

| Key | 简体中文 HUD | English HUD |
| :--- | :--- | :--- |
| `HUD_A02_LOS_TMR` | `[通联] 地球地平线遮挡倒计时：00:45` | `[COMMS] EARTH OCCULTATION (LOS) IN: 00:45` |
| `HUD_A02_RCS_TIP` | `[操控] 握住右侧姿态摇杆，将三轴角速度归零至绿区` | `[CTRL] GRIP ATTITUDE STICK — ZERO 3-AXIS RATE IN GREEN` |
| `HUD_A02_LOS_NOW` | `[黑障] 信号中断 (LOS) · 月球背面无线电静默` | `[BLACKOUT] LOSS OF SIGNAL (LOS) · FARSIDE RADIO SILENCE` |
| `HUD_A02_CORR_OK` | `[航迹] 艾特肯脊四号站应急下降走廊已锁定` | `[NAV] AITKEN-RIDGE OUTPOST 04 DESCENT CORRIDOR LOCKED` |

#### 2.2 Act 02 语音与字幕脚本

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 触发时机 |
| :--- | :--- | :--- | :--- | :--- |
| `ACT02_VO_001` | 周岚 (HOME-BASE) | 月背一号，家园台收到你的陀螺告警。别急，推杆力度放轻，用冷气微推把旋转压下来。 | Farside-1, Home-Base reads your gyro alert. Easy on the stick—damp that spin with short RCS bursts. | 漂移开始，地球仍可见 |
| `ACT02_VO_002` | 周岚 (HOME-BASE) | 主轨道已经偏出自动返航窗了……听好，你必须在前方切入艾特肯脊四号站迫降。 | Your orbit slipped the auto-return window... Listen, you must divert to Outpost 04 at Aitken-Ridge. | 姿态稳定 40% 时 |
| `ACT02_VO_003` | VESTA-7 | 地球高度角低于三度。通信载波信噪比急剧下降。 | Earth elevation below three degrees. Carrier signal-to-noise degrading rapidly. | 地球边缘触及月平线 |
| `ACT02_VO_004` | 周岚 (HOME-BASE) | [静电渐强] ……前哨站半年前封存了，三座中继离线……着陆后用「太空邮箱」——[滋——] | [Rising static] ...Outpost sealed six months ago, three relays dark... After touchdown, use the Space Mailbox— [KSSH—] | 地球完全沉入月背 |
| `ACT02_VO_005` | VESTA-7 | 地月直连信号中断。现在我们彻底进入月球背面。 | Direct Earth link lost. We are now completely behind the Moon. | 静电截断后 2 秒彻底静默 |
| `ACT02_VO_006` | VESTA-7 | 姿态角速度已收敛。艾特肯脊四号着陆区位于下方两公里。准备接管手动反推。 | Angular rate stabilized. Outpost 04 landing pad is two kilometers below. Prepare for manual retro-burn. | 姿态归零，切入 Act 03 |

---

### Act 03：手动反推制动与月面软着陆（Manual Retro-Burn & Lunar Touchdown）

#### 3.1 HUD 高度与着陆判定面板

| Key | 简体中文 HUD | English HUD |
| :--- | :--- | :--- |
| `HUD_A03_TIP` | `[着陆] 左手推拉反推油门减速 · 右手消除水平漂移` | `[LAND] LEFT THROTTLE TO BRAKE · RIGHT STICK TO ZERO DRIFT` |
| `HUD_A03_FOCUS` | `[提示] 按 Y / H 键可切换专注模式，折收侧翼窗口` | `[TIP] PRESS Y / H FOR FOCUS MODE TO CLEAR SIDE PANELS` |
| `HUD_A03_LIMIT` | `[安全阈值] 垂直速度 ≤ 3.5 m/s · 水平 ≤ 2.0 m/s · 倾角 ≤ 12°` | `[LIMITS] V-SPEED ≤ 3.5 m/s · H-DRIFT ≤ 2.0 m/s · TILT ≤ 12°` |
| `HUD_A03_WARN_V` | `[告警] 下降速率过高！立即加大反推推力` | `[ALERT] SINK RATE CRITICAL! INCREASE RETRO THRUST` |
| `HUD_A03_WARN_H` | `[告警] 横向滑移过大！修正着陆点中心` | `[ALERT] LATERAL DRIFT EXCESSIVE! CENTER ON PAD` |
| `HUD_A03_WARN_F` | `[告警] 剩余推进剂低于 15%` | `[ALERT] PROPELLANT BELOW 15%` |
| `HUD_A03_CONTACT` | `[接触灯亮] 着陆支架已触月 · 主引擎熄火` | `[CONTACT LIGHT] LANDING GEAR TOUCHDOWN · ENGINE CUTOFF` |

#### 3.2 Act 03 语音与字幕脚本

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 触发时机 |
| :--- | :--- | :--- | :--- | :--- |
| `ACT03_VO_001` | VESTA-7 | 高度两千米。着陆雷达已锁定前哨站信标灯。左手节流阀交由你手动控制。 | Altitude two thousand meters. Landing radar locked on outpost floodlights. Left throttle is yours. | 下降门 `CP_03` 开启 |
| `ACT03_VO_002` | VESTA-7 | 高度五百米。注意左侧雷达坡度环，避开陨石坑边缘。 | Five hundred meters. Watch the slope ring on left radar; stay clear of crater rims. | 高度 ≤ 500m |
| `ACT03_VO_003` | VESTA-7 | 高度一百二十米。月尘扬起，保持视线紧盯速度矢量。 | One hundred twenty meters. Regolith dust rising—keep your eyes on the velocity vector. | 高度 ≤ 120m |
| `ACT03_VO_004` | VESTA-7 | 三十米……十五米……保持轻柔制动。 | Thirty meters... fifteen... feather the throttle. | 高度 ≤ 30m |
| `ACT03_VO_005` | VESTA-7 | 接触灯亮！主反推已关机。我们安全落在艾特肯脊了。 | Contact light! Main engine cutoff. We are safely down on Aitken-Ridge. | 软着陆成功 |
| `ACT03_VO_006` | VESTA-7 | 姿态陀螺彻底损毁，无法盲飞返航。请穿戴 EVA 装具出舱，修复三座中继塔并接入太空邮箱。 | Attitude gyro is beyond field reset—blind ascent is impossible. Suit up for EVA, restore the three relays, and reach the Space Mailbox. | 着陆后 3 秒，引导气闸 |

---

### Act 04：1/6G 低重力 EVA 与三节点中继校准（Low-G EVA & 3-Node Relay Alignment）

#### 4.1 EVA 腕部全息终端 HUD 文本

| Key | 简体中文 HUD | English HUD |
| :--- | :--- | :--- |
| `HUD_A04_WRIST` | `[腕表] 抬起左手腕查看氧气、中继方位与证物包` | `[WRIST] RAISE LEFT WRIST FOR O2, RELAY COMPASS & EVIDENCE` |
| `HUD_A04_O2_LOW` | `[生命维持] 氧气余量低于 25% · 请前往就近墙式充氧桩` | `[LIFE] OXYGEN BELOW 25% · REFILL AT NEAREST O2 WALL STATION` |
| `HUD_A04_O2_FULL` | `[充氧] 气密接口已连接 · 宇航服氧气恢复至 100%` | `[REFILL] UMBILICAL LOCKED · SUIT OXYGEN RESTORED TO 100%` |
| `HUD_A04_N1_OBJ` | `[节点 Alpha] 邻近发电区 · 合闸并校准相位波形` | `[NODE ALPHA] NEAR GENERATOR · CLOSE BREAKER & MATCH PHASE` |
| `HUD_A04_N2_OBJ` | `[节点 Beta] 邻近钻探脊 · 旋转手轮听取谐波锁定 L2` | `[NODE BETA] NEAR MINING RIDGE · DIAL WHEELS TO L2 HARMONIC` |
| `HUD_A04_N3_OBJ` | `[节点 Gamma] 邻近月面车高台 · 拆换受损陀螺核心` | `[NODE GAMMA] NEAR ROVER RIDGE · SWAP DAMAGED GYRO CORE` |
| `HUD_A04_ALL_OK` | `[中继] 三节点网状同步完成 · 前哨站主气闸已解锁` | `[RELAY] 3-NODE MESH LOCKED · OUTPOST AIRLOCK UNLOCKED` |

#### 4.2 Act 04 语音与字幕脚本

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 触发时机 |
| :--- | :--- | :--- | :--- | :--- |
| `ACT04_VO_001` | VESTA-7 | 气闸泄压完成。外部气压为零。欢迎踏上无人注视的月球背面。 | Airlock depressurized. Exterior pressure zero. Welcome to the unseen side of the Moon. | 气闸门 `BP_Sliding_Door` 开启 |
| `ACT04_VO_002` | VESTA-7 | 当前重力为地球的六分之一。抬起左手腕即可唤出全息罗盘，蓝光电缆通向三座离线中继。 | Gravity is one-sixth Earth normal. Raise your left wrist for the holo-compass; glowing cables lead to all three relays. | 首次踏上月面 |
| `ACT04_VO_003` | VESTA-7 | 到达节点 Alpha。先合上发电站隔离闸，再拖动滑块让双频相位重合。 | Node Alpha reached. Throw the power breaker, then align the dual phase waveforms. | 抵达 Node Alpha |
| `ACT04_VO_004` | VESTA-7 | 供电稳压已锁相！中继进度：一杠三。沿途留意前哨站遗留的数据核心与封存日志。 | Power bus locked! Relay progress: one of three. Watch for sealed data cores and logs left behind here. | 完成 Node Alpha |
| `ACT04_VO_005` | VESTA-7 | 到达节点 Beta。请双手旋拧方位与俯仰手轮——当静电转为清澈纯音时，说明天线已对准拉格朗日 L2 中继星。 | Node Beta reached. Turn the azimuth and elevation wheels—when static resolves into a pure harmonic tone, L2 is locked. | 抵达 Node Beta |
| `ACT04_VO_006` | VESTA-7 | 谐波共振确认！L2 光学走廊已捕捉微弱握手信号。中继进度：二杠三。 | Harmonic lock confirmed! Weak handshake detected on the L2 optical corridor. Progress: two of three. | 完成 Node Beta |
| `ACT04_VO_007` | VESTA-7 | 到达节点 Gamma。它的稳定陀螺核心已经热烧蚀卡死。拔下损毁模块，从旁边应急箱换上备用核心并旋紧锁死。 | Node Gamma reached. Its stabilizer gyro is thermally fused. Pull the damaged unit, slot the spare from the crate, and twist to lock. | 抵达 Node Gamma |
| `ACT04_VO_008` | VESTA-7 | 三节点全网锁相成功！前哨站主舱气闸已恢复加压权限。进去启动「太空邮箱」吧。 | All three relay nodes synchronized! Outpost main airlock pressurized and unlocked. Head inside to boot the Space Mailbox. | 完成 Node Gamma |

---

### Act 05：太空邮箱交互与求救数据包发送（Space Mailbox Compose & Dispatch）

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 触发时机 |
| :--- | :--- | :--- | :--- | :--- |
| `ACT05_VO_001` | VESTA-7 | 核心舱加压稳定。正前方就是艾特肯脊四号站的「太空邮箱」——专为月背窄带越障通信设计的光学信箱。 | Core cabin pressurized. Ahead stands Outpost 04's Space Mailbox—built for farside narrowband optical relay. | 踏入 `BP_Station_01` 通信核心舱 |
| `ACT05_VO_002` | VESTA-7 | 你可以将沿途寻获的月面证物放入左侧扫描槽，再选定汇报立场与个人附言。地球只能依据你发出的内容研判。 | Slot any lunar evidence you recovered on the left, then choose your mission stance and postscript. Earth can only judge by what you send. | 太空邮箱终端激活 |
| `ACT05_VO_003` | VESTA-7 | 数据包校验通过。请紧握右侧实体发射拉闸向下拉到底，将这封信送上三十八万公里之外。 | Packet checksum valid. Grip the physical dispatch lever on the right and pull down to send this letter across 384,000 kilometers. | 立场与附言就绪 |
| `ACT05_VO_004` | VESTA-7 | 光学脉冲已离站！经由 L2 中继星折射转发……预计接收地球人工研判与延迟回信还需片刻。 | Optical burst away! Refracting via L2 relay... Stand by for Earth telemetry review and delayed reply. | 物理拉闸拉到底，切入 Act 06 |

---

### Act 06：延迟地球回信与分支抉择（Delayed Earth Reply & Branching Choice）

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 触发时机 |
| :--- | :--- | :--- | :--- | :--- |
| `ACT06_VO_001` | VESTA-7 | 链路静默中。电波往返地月只要两点六秒，但在漫长宇宙里，等待另一个人的回答总是显得更久。 | Carrier quiet. Light crosses Earth and Moon in 2.6 seconds—yet waiting for another human voice always feels longer. | 静默等待第 6 秒 |
| `ACT06_VO_002` | VESTA-7 | 捕捉到强载波！L2 下行缓冲解码中……来自家园台的地球回信已送达。 | Strong carrier acquired! Decoding L2 downlink buffer... Delayed reply from Home-Base has arrived. | 静默第 18 秒，绿灯亮起 |
| `ACT06_VO_003` | VESTA-7 | 回信已全部展开在右翼档案窗。指挥部给出了评估，但按下哪一枚最终协议开关，由在月背的你决定。 | Full reply displayed on the right archive panel. Command gave their assessment, but the final protocol switch belongs to you here on the farside. | 玩家阅读地球回信完毕 |
| `ACT06_VO_004` | VESTA-7 | 警告：最终协议一旦执行将不可撤销。请确认你的选择并掀开安全盖按下执行键。 | Warning: Final protocol execution is irreversible. Confirm your choice, flip the safety guard, and engage. | 玩家悬停于三大终章协议前 |

---

### Act 07：终章演算收束与任务结算 HUD（Ending Sequences & Debrief HUD）

（三大完整可玩终章剧本见第 5 节，此处列结算空间面板文案）

| Key | 简体中文 HUD | English HUD |
| :--- | :--- | :--- |
| `HUD_A07_TITLE` | `任务归档 · SELENE-09 / FARSIDE DRIFT` | `MISSION ARCHIVE · SELENE-09 / FARSIDE DRIFT` |
| `HUD_A07_END_TAG` | `本次达成结局：{EndingName}（图鉴已解锁 {X}/3）` | `ENDING REACHED: {EndingName} (ARCHIVE {X}/3)` |
| `HUD_A07_STAT_LAND` | `着陆评价：{Grade} · 触地垂直速度 {Vz} m/s` | `TOUCHDOWN: {Grade} · IMPACT V-SPEED {Vz} m/s` |
| `HUD_A07_STAT_EVD` | `提交月面证物：{Count}/3 · 中继同步：3/3` | `EVIDENCE DISPATCHED: {Count}/3 · RELAYS: 3/3` |
| `HUD_A07_BTN_BRANCH` | `返回太空邮箱（重选回信与结局）` | `RETURN TO SPACE MAILBOX (REPLAY BRANCHES)` |
| `HUD_A07_BTN_HARD` | `二周目：无辅助硬核降落挑战` | `NEW RUN: HARDCORE NO-SAS LANDING` |
| `HUD_A07_BTN_FREE` | `月背自由探索模式（连续巡航）` | `FARSIDE FREE-ROAM (CONTINUOUS CRUISE)` |

---

## 3. 三份月面证物完整双语档案（3 Lunar Evidence Artifacts）

玩家在 Act 04 月面 EVA 期间可探索并拾取以下 3 份高叙事密度证物；是否将其装入太空邮箱会直接触发地球回信中的专项评价附注，并解锁完整真相拼图。

### `EVD-01`：黑匣子微震频谱磁芯（Seismic Black-Box Core）
- **拾取位置（映射现有资产）**：`BP_Mining_Station` 深层岩芯钻探台侧翼控制台（闪烁琥珀指示灯）。
- **3D 检视说明（ZH）**：记录着艾特肯盆地下方 14 公里处的周期性极低频微震回波。它并非陨石撞击余波，而是一处史前熔岩管空腔在潮汐应力下规律呼吸般的微弱共振——这解释了为何旧班组执意将前哨站锚定在这片无人荒原。
- **3D 检视说明（EN）**：Records periodic ultra-low-frequency seismic echoes 14 km beneath the Aitken rim. Not an impact aftershock, but a vast primordial lava-tube cavity resonating under lunar tidal stress—revealing why the previous team anchored Outpost 04 in this barren stretch.
- **太空邮箱附加摘要（ZH）**：`[附件 #01] 深层空腔潮汐微震谱 · 确认艾特肯脊具备天然辐射屏蔽地质结构。`
- **太空邮箱附加摘要（EN）**：`[ATTACH #01] Deep-cavity tidal seismic profile · Confirms natural radiation-shielded subsurface geology.`

### `EVD-02`：封存气闸舱交接日志（Sealed Airlock Handover Log）
- **拾取位置（映射现有资产）**：受损月面漫游车 `BP_Lunar_Roving_Vehicle` 尾部工具舱（邻近 `BP_Station_01` 外侧气闸）。
- **3D 检视说明（ZH）**：前任值守员留下的硬拷贝磁带日志。半年前一场日冕物质抛射摧毁了旧中继网，返航舱燃料裕度只够单人净重离月——他们被迫在「带走全部深空样本」与「全员空载撤离」之间做出撕裂的选择，最终将样本封存在冷凝槽内，留下字条：「愿后来者修好这只邮箱。」
- **3D 检视说明（EN）**：Hardcopy magnetic log from the prior crew. Six months ago, a CME fried the old relay array; ascent propellant could barely lift bare crew mass. Forced to choose between full cores and empty-handed survival, they sealed the samples in cryo-storage with one note: "May the next visitor mend the mailbox."
- **太空邮箱附加摘要（ZH）**：`[附件 #02] 前哨站紧急封存交接记录 · 证实撤离窗质量约束与旧中继烧毁成因。`
- **太空邮箱附加摘要（EN）**：`[ATTACH #02] Emergency seal handover log · Verifies ascent mass constraint and prior CME relay loss.`

### `EVD-03`：原初太阳风氦晶样本舱（Primordial Solar-Wind Helium Capsule）
- **拾取位置（映射现有资产）**：`BP_Power_Generator` 旁低温冷凝阵列主槽（需短暂稳压后弹出取样）。
- **3D 检视说明（ZH）**：一枚封装在双层真空钛筒内的月背深层岩屑晶核。因月球背面四十亿年不受地球磁尾干扰，晶格中完整封存着最原始的早期太阳风同位素指纹；但它的主动低温锁仅剩最后 72 小时余电。
- **3D 检视说明（EN）**：A vacuum-sealed titanium canister holding deep farside regolith crystals. Shielded from Earth's magnetotail for four billion years, its lattice preserves pristine primordial solar-wind isotopes—yet its active cryo-lock holds only 72 hours of reserve power.
- **太空邮箱附加摘要（ZH）**：`[附件 #03] 四十亿年太阳风同位素样本遥测 · 极高科研价值，主动低温锁仅余 72 小时。`
- **太空邮箱附加摘要（EN）**：`[ATTACH #03] 4-billion-year solar-wind isotope telemetry · High scientific priority; 72h cryo-power remaining.`

---

## 4. 太空邮箱完整 UI 文案与电文拼装系统（Space Mailbox UI Copy）

### 4.1 终端四区界面固定标签

| UI Key | 简体中文界面文案 | English UI Copy |
| :--- | :--- | :--- |
| `MAIL_HDR_TITLE` | `太空邮箱 · 艾特肯脊四号光学上行终端` | `SPACE MAILBOX · OUTPOST 04 OPTICAL UPLINK` |
| `MAIL_HDR_LINK` | `中继路径：月背四号站 ➔ 拉格朗日 L2 ➔ 地球家园台` | `ROUTE: OUTPOST-04 ➔ LAGRANGE L2 ➔ EARTH HOME-BASE` |
| `MAIL_SEC_EVD` | `01 / 证物装载槽（已挂载 {N}/3）` | `01 / EVIDENCE SLOTS ({N}/3 LOADED)` |
| `MAIL_EVD_EMPTY` | `空槽位 · 拖入或点击月面证物以编入电文` | `EMPTY SLOT · DROP OR SELECT LUNAR ARTIFACT` |
| `MAIL_SEC_STANCE` | `02 / 选择本次电文核心立场` | `02 / SELECT MISSION DISPATCH STANCE` |
| `MAIL_SEC_PS` | `03 / 附加一段私人寄语（刻入尾帧）` | `03 / APPEND PERSONAL POSTSCRIPT (TAIL FRAME)` |
| `MAIL_SEC_SEND` | `04 / 校验完毕 · 拉下右侧实体发射闸发送` | `04 / CHECKSUM OK · PULL RIGHT LEVER TO DISPATCH` |
| `MAIL_ERR_NO_STANCE` | `[阻断] 请先选择至少一项核心立场再拉闸发射` | `[BLOCKED] SELECT A CORE STANCE BEFORE PULLING LEVER` |
| `MAIL_TX_ACTIVE` | `窄带激光发射中…… 光行时 + 中继校验` | `NARROWBAND OPTICAL TX... LIGHT-TIME + RELAY CHECK` |
| `MAIL_TX_WAIT` | `电文已跨越月背 · 等待来自 384,400 KM 外的回音` | `PACKET CLEARED FARSIDE · AWAITING ECHO FROM 384,400 KM` |

### 4.2 三大核心立场卡片（Core Stance Options）

| Option Key | 简体中文标题与正文预览 | English Title & Packet Preview |
| :--- | :--- | :--- |
| `STANCE_RETURN` | **【请求紧急返航窗口】**“暮光四号结构完整，但我单人无力维持前哨越冬。请家园台根据现有燃料为我解算单程近月返航烧蚀曲线，我必须活着回家。” | **[REQUEST EMERGENCY RETURN WINDOW]** "Dusk-4 hull is intact, but I cannot sustain winter-over alone. Compute a one-way ascent burn for remaining propellant—I need to come home alive." |
| `STANCE_STAY` | **【申请启动越冬留守协议】**“三座中继已重新点亮，前哨站越冬电源仍可重启。若现在弃站撤离，这片月背与样本将再次陷入黑暗。请批准我留守艾特肯脊，等待下一艘补给舰。” | **[REQUEST FARSIDE WINTER-OVER WATCH]** "All three relays are alive and the winter reactor can restart. If I abandon Outpost 04 now, the farside and its cores go dark again. Authorize me to hold Aitken-Ridge until relief arrives." |
| `STANCE_DRIFT` | **【启动自主漂流信标方案】**“推进剂不足以同时把我和全部样本带回地面。我提议将封装样本与全量遥测射入地月转移轨，自己则进入低功耗近月停泊轨化作活体信标，为后来的救援船指路。” | **[PROPOSE AUTONOMOUS DRIFT BEACON]** "Fuel cannot lift both me and the full cores home. Let me sling the evidence pod onto a trans-Earth trajectory while I enter a low-power lunar parking drift as a live beacon for rescue." |

### 4.3 三段可选私人附言（Personal Postscript Options）

| PS Key | 收件对象 | 简体中文私人附言 | English Personal Postscript |
| :--- | :--- | :--- | :--- |
| `PS_FAMILY` | 致地球上的家人 | 「月亮背面看不见地球，也看不见灯火。但我记得客厅窗台那盏暖黄的灯——等我穿过阴影区，第一眼就找那颗蓝色的星。」 | "From the farside, there is no Earth and no city glow. Yet I remember the warm lamp on our living-room sill—the moment I clear the shadow, I'll look for that pale blue dot first." |
| `PS_CONTROL` | 致周岚与家园台 | 「周姐，当年在模拟器里你总笑我降落太狠。刚才那次手动反推，我把垂直速度压在了三米以内——算我及格了吧？」 | "Dr. Zhou, you always teased me for heavy landings in the sim. On that manual retro-burn just now, I nailed the sink rate under three meters per second—do I finally pass?" |
| `PS_FUTURE` | 致下一位抵达月背的人 | 「如果你以后在这里读到这封信的存档：三座中继已经校好，充氧桩还留着气。别怕月背的安静，你不是第一个在这里听见自己心跳的人。」 | "If someone reads this archive here years from now: the relays are aligned and the oxygen wall still holds pressure. Don't fear the farside silence—you're not the first to hear your own heartbeat here." |

---

## 5. 三封地球延迟回信与三大可玩结局全剧本（Earth Replies & Endings）

### 5.1 动态回信组装规则（Dynamic Reply Logic）

- **主信体选择**：由玩家在 Act 05 选择的 `MailboxStance` 决定（`REPLY_A` / `REPLY_B` / `REPLY_C`）。
- **证物动态附注（Evidence Addendum）**：根据装入太空邮箱的证物数自动拼接到回信中段：
  - `0 份证物`（`ADDENDUM_0`）：*中文*：「注：本次未收到前哨站科学载荷数据包，指挥部仅基于你的飞船遥测做出安全评估。」 / *EN*: `"Note: No outpost scientific payloads received; Flight Dynamics assessed safety purely from lander telemetry."`
  - `1–2 份证物`（`ADDENDUM_PARTIAL`）：*中文*：「注：你传回的月面证物已由深空科学组紧急解码，证实艾特肯脊封存记录并非误报，你的徒步搜集挽救了关键一手资料。」 / *EN*: `"Note: Your recovered lunar artifacts have been decoded by Science Ops, confirming Outpost 04's records were no false alarm. Your EVA saved vital primary data."`
  - `3 份全证物`（`ADDENDUM_FULL`）：*中文*：「注：全部三份月面证物——深层熔岩管微震谱、旧班组交接日志与四十亿年太阳风氦晶遥测——已完整入库！科学委员会将此次发现定级为最高优先级，整个测控大厅刚刚为你鼓掌。」 / *EN*: `"Note: All three artifacts—deep lava-tube seismics, handover log, and 4-billion-year helium crystal telemetry—are archived intact! Science Council flagged this Priority-One; the whole control floor just broke into applause."`
- **私人附言呼应**：地球回信末尾对应回敬玩家所选的 `PS_FAMILY` / `PS_CONTROL` / `PS_FUTURE` 一句话温情落款，确保「发出的信真正被地球读懂」。
- **最终自主权**：无论地球回复倾向如何，Act 06 终章面板仍向玩家开放全部 3 枚协议开关（推荐项带绿色授权光环，其余项带琥珀覆写确认），保障玩家终极叙事自由。

---

### 分支 A：地球回信 A & 结局 A — 轨道返航（ORBITAL RETURN）

#### 地球延迟回信 A（`REPLY_A`）
- **发件人**：家园台 · 周岚（`HOME-BASE // ZHOU LAN`） | **通信延迟**：`00:00:02.6 + 人工解算 14m`
- **简体中文正文**：
  > 「月背一号，收到你的来信。听着——没有人比你的生命更重要。轨道动力学组已经把应急返航曲线写入了你的中控窗：抛弃外部科学挂架与多余配重，你的暮光四号还剩足够冲出艾特肯重力井并切入近月安全对接轨的推进剂。
  > `{DYNAMIC_EVIDENCE_ADDENDUM}`
  > 返航窗口将在九十秒后打开。一旦升空越过晨昏线，地球就会重新出现在你的正前方，我们会一路牵引你回来。
  > `{PS_ECHO_LINE}` —— 回家吧，林。家园台一直在频率上等你。」
- **English Body**：
  > "Farside-1, we have your letter. Listen closely—nothing out there outweighs bringing you home. Flight Dynamics has uploaded an emergency ascent curve to your center panel: jettison exterior cargo racks and ballast, and Dusk-4 holds just enough propellant to clear Aitken's gravity well into a safe rendezvous orbit.
  > `{DYNAMIC_EVIDENCE_ADDENDUM}`
  > Your ascent window opens in ninety seconds. The moment you climb past the terminator, Earth will rise dead ahead, and we will guide you every meter back.
  > `{PS_ECHO_LINE}` — Come home, Lin. Home-Base is holding your frequency."

#### 结局 A 实机可玩终章脚本（`END_A_ORBITAL_RETURN`）
- **玩家实机动作**：回到暮光四号座舱 → 掀开红色安全盖按下 `PROTOCOL A: ASCENT BURN` → 亲手将左侧实体节流阀推满至 `100%` 点火升空。

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 镜头与视听演出 |
| :--- | :--- | :--- | :--- | :--- |
| `END_A_VO_001` | VESTA-7 | 外部配重已抛离。上升段主引擎点火——艾特肯脊四号站，再见。 | External ballast jettisoned. Ascent engine ignition—goodbye, Outpost 04. | 舱体低频震颤，月尘被橘白尾焰吹散，脚下前哨站迅速缩小 |
| `END_A_VO_002` | VESTA-7 | 轨道倾角稳定，正在越过月球晨昏线……注意正前方地平线。 | Orbital inclination nominal. Crossing the lunar terminator... Watch the horizon ahead. | 漫长漆黑之后，一道湛蓝弧光从漆黑月面边缘破晓升起（`Earth`） |
| `END_A_VO_003` | 周岚 (HOME-BASE) | [短暂静电后清澈响起] 月背一号，欢迎回到阳光里。我看到你的回波了，轨迹完美。 | [Brief static clears into warm clarity] Farside-1, welcome back into the sunlight. I have your transponder—trajectory is textbook. | 空间音频中静电瞬间散尽，温暖弦乐与地球无线电涌入座舱 |
| `END_A_VO_004` | VESTA-7 | 地球直连已恢复。目标：回家。 | Direct Earth link restored. Destination: Home. | 淡出进入任务结算，解锁结局图鉴 A「轨道返航」 |

---

### 分支 B：地球回信 B & 结局 B — 月背守望（FARSIDE WATCH）

#### 地球延迟回信 B（`REPLY_B`）
- **发件人**：家园台 · 周岚 & 深空联合任务组（`HOME-BASE // JOINT OPS`）
- **简体中文正文**：
  > 「月背一号，你在电文里的坚持让整个测控厅沉默了足足一分钟。我们核对了前哨站刚传回的电力遥测——主堆冷却回路完好，只要你手动接通越冬核电微网，艾特肯脊不仅能保住全部冷凝样本，还能维持整整十八个月的宜居加压与全天候对地通信。
  > `{DYNAMIC_EVIDENCE_ADDENDUM}`
  > 下一艘无人补给与接替飞船『嫦娥-拾遗号』已提前排入六周后的地月转移窗口。如果你确认留下，你就是人类历史上第一位在月球背面独自点亮过冬灯火的守望者。
  > `{PS_ECHO_LINE}` —— 别关掉太空邮箱。从今天起，地球每天都会给你写信。」
- **English Body**：
  > "Farside-1, your resolve in that dispatch left the entire control hall silent for a full minute. We verified the newly restored power telemetry—the primary reactor cooling loop is intact. If you manually engage the winter-over microgrid, Aitken-Ridge can preserve every cryo-core and sustain full pressurization and Earth comms for eighteen months.
  > `{DYNAMIC_EVIDENCE_ADDENDUM}`
  > Relief and resupply mission 'Pathfinder-Reliever' has been moved up to a six-week trans-lunar window. If you choose to stay, you become the first human in history to keep a winter light burning alone on the lunar farside.
  > `{PS_ECHO_LINE}` — Keep the Space Mailbox open. Starting tonight, Earth will write to you every single day."

#### 结局 B 实机可玩终章脚本（`END_B_FARSIDE_WATCH`）
- **玩家实机动作**：立于前哨站观景主控台 → 推下 `PROTOCOL B: WINTER-OVER GRID` 实体电源总闸 → 望向窗外 `SCI_FI_Moon_Base` 与 `BP_Outdoor_Floodlight_01` 阵列逐排亮起。

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 镜头与视听演出 |
| :--- | :--- | :--- | :--- | :--- |
| `END_B_VO_001` | VESTA-7 | 越冬核电微网已并网。冷凝样本槽供电恢复无限期维持。 | Winter-over microgrid online. Cryo-sample storage stabilized indefinitely. | 远方 `BP_Power_Generator` 传出低沉稳定的嗡鸣，基地供电指示由红转青 |
| `END_B_VO_002` | VESTA-7 | 外场泛光灯阵列点亮。三座中继塔转入全天候深空守望模式。 | Exterior floodlight array energized. All three relay towers locked to continuous deep-space watch. | 漆黑月背荒原上，一排排冷白泛光灯依次撕开死寂，照亮停驻的暮光四号与月面车 |
| `END_B_VO_003` | 周岚 (HOME-BASE) | [经 L2 稳定中继传来] 艾特肯脊四号站，我们从轨道卫星红外图上看到你的灯光了——像黑海里唯一一座灯塔。晚安，守望者。 | [Clear via L2 relay] Outpost 04, our orbital infrared just spotted your lights—a single lighthouse in a black sea. Goodnight, Watchkeeper. | 太空邮箱终端亮起柔和的「1 封新待读来信」琥珀呼吸灯 |
| `END_B_VO_004` | VESTA-7 | 太空邮箱已设为永久守候信道。下一班地球来信将于六小时后抵达。 | Space Mailbox set to permanent watch channel. Next Earth dispatch arrives in six hours. | 淡出进入任务结算，解锁结局图鉴 B「月背守望」 |

---

### 分支 C：地球回信 C & 结局 C — 漂流信标（DRIFT BEACON）

#### 地球延迟回信 C（`REPLY_C`）
- **发件人**：家园台 · 周岚（`HOME-BASE // ZHOU LAN`）
- **简体中文正文**：
  > 「林，我本来想直接否决你的方案——这太冒险了。但轨道力学组跑完了三轮蒙特卡洛验算，结果显示你是对的：把满载月面证物的转移舱以高椭圆轨弹射回地球，同时让暮光四号切入高度四百公里的近月极轨低功耗滑行，你在那条轨道上每两小时就会绕出月背阴影一次，再也不受通信黑障阻隔。
  > `{DYNAMIC_EVIDENCE_ADDENDUM}`
  > 远轨道救援驳船已在月球门户站加注完毕，只需四十八小时就能与你的漂流轨道交会。这四十八小时里，你会是月球上空最安静也最明亮的一颗人造星辰。
  > `{PS_ECHO_LINE}` —— 保持信标长鸣，我们正在来接你的路上。」
- **English Body**：
  > "Lin, I almost vetoed your proposal on the spot—it's audacious. Yet Flight Dynamics ran three Monte Carlo sweeps, and the math backs you: slinging the evidence pod onto a high-eccentricity Earth-return arc while Dusk-4 enters a 400 km low-power lunar polar drift brings you out of the farside shadow every two hours—no more blackout.
  > `{DYNAMIC_EVIDENCE_ADDENDUM}`
  > The orbital rescue tug is fueling at Lunar Gateway now; it will rendezvous with your drift track in forty-eight hours. Until then, you'll be the quietest, brightest human star circling the Moon.
  > `{PS_ECHO_LINE}` — Keep your beacon singing. We are already on our way to bring you in."

#### 结局 C 实机可玩终章脚本（`END_C_DRIFT_BEACON`）
- **玩家实机动作**：回到座舱执行 `PROTOCOL C: BEACON SLINGSHOT` → 按下「载荷弹射分离（RELEASE POD）」开关目送证物光点飞向深空 → 依次关闭座舱冗余照明开关，只留一颗规律跳动的射频信标灯。

| Line ID | 说话人 | 简体中文台词 / 字幕 | English Voice / Subtitle | 镜头与视听演出 |
| :--- | :--- | :--- | :--- | :--- |
| `END_C_VO_001` | VESTA-7 | 证物转移舱解锁弹射。地月转移轨偏差小于零点零一度——它们正在飞往地球。 | Evidence transfer pod released. Trans-Earth injection error under 0.01 degrees—they are heading home. | 窗外一枚带琥珀示踪灯的银色胶囊笔直划破璀璨银河（`8k_stars_milky_way`） |
| `END_C_VO_002` | VESTA-7 | 暮光四号已入轨四百公里近月极轨。主推进熄火，切换低功耗漂流休眠模式。 | Dusk-4 stable in 400 km polar drift orbit. Main engines off; entering low-power beacon standby. | 舱内主灯柔和暗下，只剩星光照在金属窗框上，飞船平稳无晕缓慢滑过月面晨昏线 |
| `END_C_VO_003` | 周岚 (HOME-BASE) | [伴随每两秒一声温暖规律的脉冲应答音] 收到你的信标节拍了，月背一号。救援艇已离港，倒计时四十七小时五十九分。放心睡一会儿吧。 | [Over a gentle rhythmic 2-second transponder ping] We hear your beacon pulse, Farside-1. Rescue tug departed—forty-seven hours, fifty-nine minutes to capture. Get some rest. | 窗外蔚蓝地球与银白月球边缘同框入画，稳定心跳与射频信标节拍渐渐融合 |
| `END_C_VO_004` | VESTA-7 | 漂流信标持续播发中……距离轨道救援交会：47:59:00。 | Drift beacon transmitting... Time to orbital rescue capture: 47:59:00. | 淡出进入任务结算，解锁结局图鉴 C「漂流信标」 |

### 私人附言动态回敬映射表（`{PS_ECHO_LINE}`）

| 玩家所选附言 | 简体中文回信呼应句 | English Reply Echo Line |
| :--- | :--- | :--- |
| `PS_FAMILY` | 「另外，你家里人托我转告：客厅窗台那盏灯，他们今天晚上不会关。」 | "Also, your family asked me to tell you: they're leaving that living-room sill lamp on all night." |
| `PS_CONTROL` | 「顺便说一句——刚才那次手动着陆的遥测我看了，完美及格，算你赢了。」 | "By the way—I checked your manual touchdown telemetry. Passed with flying colors. You win." |
| `PS_FUTURE` | 「你留给后来者的那句话，我们已刻进艾特肯脊永久航行日志的第一页。」 | "Those words you left for the next traveler? We etched them onto page one of Outpost 04's permanent log." |

---

## 6. 失败状态、崩溃自愈与生命周期提示文案（Failure & Recovery Copy）

| Prompt Key | 触发场景 | 简体中文诊断提示与重试文案 | English Diagnostic & Retry Copy |
| :--- | :--- | :--- | :--- |
| `FAIL_LAND_SPEED` | 着陆垂直超速（`> 3.8 m/s`） | **着陆结构过载**：触地垂直速度 `{Vz} m/s` 超出缓冲极限。建议在 150 米处提前加大左手反推推力。<br>`[3 秒回滚下降门]` · `[开启 SAS 辅助重试]` | **GEAR IMPACT OVERLOAD**: Sink rate `{Vz} m/s` exceeded strut rating. Apply heavier retro thrust above 150m.<br>`[RETRY DESCENT GATE]` · `[RETRY WITH SAS ASSIST]` |
| `FAIL_LAND_TILT` | 着陆倾角过大或侧滑倾覆 | **着陆支架倾覆**：触地倾角 `{Deg}°` / 水平速度 `{Vxy} m/s` 过高。请利用左翼雷达消除横向滑移。<br>`[3 秒回滚下降门]` | **LANDER TIP-OVER**: Touchdown tilt `{Deg}°` or lateral drift `{Vxy} m/s` too high. Zero horizontal drift via left radar.<br>`[RETRY DESCENT GATE]` |
| `FAIL_LAND_FUEL` | 空中推进剂耗尽 | **主推进剂耗尽**：高度 `{Alt}m` 处燃料归零。减少高空无谓悬停，保留燃料用于末段制动。<br>`[3 秒回滚下降门]` | **PROPELLANT DEPLETED**: Fuel exhausted at `{Alt}m`. Avoid prolonged hover; save burn for terminal braking.<br>`[RETRY DESCENT GATE]` |
| `FAIL_EVA_O2` | EVA 氧气耗尽 | **宇航服供氧耗尽**：缺氧休克保护已触发。月面各区域均设有蓝色墙式充氧桩可随时补满氧气。<br>`[回滚至最近中继检查点（保留已收集证物）]` | **SUIT OXYGEN DEPLETED**: Hypoxia safety lock triggered. Refill anytime at blue O2 Wall Stations across the base.<br>`[RESUME LAST RELAY CHECKPOINT (EVIDENCE KEPT)]` |
| `FAIL_DRIFT_TIME` | Act 02 未能在窗口内稳住姿态 | **错失下降走廊**：轨道偏航角速度未收敛。可开启 SAS 辅助阻尼快速稳态。<br>`[回滚黑障入口]` · `[开启 SAS 协助]` | **DESCENT CORRIDOR MISSED**: Residual spin exceeded corridor gate. Enable SAS damping to stabilize smoothly.<br>`[RETRY BLACKOUT ENTRY]` · `[ENABLE SAS ASSIST]` |
| `SYS_SAVE_RECOVER` | 启动检测到主存档损坏并从 `.bak` 自愈 | `[存档保护] 检测到上次意外中断，已自动从原子备份无损恢复进度。` | `[SAVE GUARD] Unexpected shutdown detected. Progress cleanly restored from atomic backup.` |
| `SYS_HMD_RESUME` | PICO 摘镜休眠后重新戴回恢复 | `[系统已恢复] 物理与生命维持计时已为你暂停。点击任意确认键继续月背任务。` | `[SESSION RESUMED] Physics and life-support paused while away. Confirm to resume mission.` |

---

## 7. 空间音频提示表（Spatial Audio Cue Sheet）

本表面向 UE 5.5 **MetaSounds** 与 **PICO Spatial Audio（HRTF 空间化插件）** 工程落地设计，严格贯彻硬科幻「**真空外部无声，舱内/头盔骨传导真实有声**」的声学美学。音频资产混音与真机声场校调状态标注为 `[PENDING WINDOWS EXECUTION]` / `[PENDING HEADSET TEST]`。

| Cue ID | 所属幕次 | 音频描述 | 空间定位 / 声源附着点 | 声学与滤波模型 | 动态参数（RTPC）与触发条件 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `SFX_CKP_SW_CLICK` | Act 01 / 06 / 07 | 座舱重型航空金属拨动开关咔哒声 | 精确附着于对应物理开关 Mesh（近场 3D HRTF） | 高频瞬态清脆（2kHz–6kHz 突出），极短舱内早反射（RT60 `0.18s`） | 手柄近场触碰或扳机拨动瞬间触发，联动 `15ms` 触觉脉冲 |
| `SFX_CKP_PANEL_HUM` | Act 01–03 / 05–06 | 空间悬浮全息窗展开微鸣与低电平电子底噪 | 分别附着于 Window L / C / R 几何中心（3 独立 3D 声源） | 窄带电子和弦展开（`420Hz -> 840Hz`）+ 极轻 `-38 dBFS` 稳态底噪 | 窗口展开/抓握拖拽时音量平滑微升；专注模式收起时淡出 |
| `SFX_CKP_RCS_HISS` | Act 02–03 | RCS 冷气姿态微推进器短促嘶鸣 + 舱体低频传导 | 动态附着于对应喷口方向（左/右/上/下 3D 方位感） | **真空传导混合**：高频气阀嘶鸣过 `LPF 1.8kHz` 模拟舱壁隔声 + `65Hz` 次声壳体震动 | `RTPC_AngularInput`（0–1）驱动音量与高频开度；点射脉冲干脆收尾 |
| `SFX_CKP_RETRO_ROAR` | Act 03 / 07-A | 主反推引擎轰鸣与舱体金属共鸣 | 附着于座舱底部引擎舱壁（强下方方位感） | `LPF 480Hz` 舱体结构传导低频轰鸣 + 细微仪表金属共振沙沙声 | `RTPC_Throttle`（0.0–1.0）连续控制音高、低频能量与次声震动强度 |
| `SFX_CKP_GYRO_WHINE` | Act 01–02 | 受损二号陀螺异常高频摩擦啸叫与报警蜂鸣 | 附着于中控右下方陀螺舱位（3D 点声源） | `1.1kHz–2.4kHz` 不稳定振荡啸叫 + 间歇航空双音告警 | `RTPC_DriftRate`（角速度越大越尖锐）；Act 02 稳态收敛后衰减 |
| `SFX_VAC_AIRLOCK_DEPRESS` | Act 04 开场 | 气闸舱高速抽气泄压与过渡至绝对真空 | 环绕气闸舱壁四隅（3D 多点衰减） | 宽频气流声在 4 秒内通过动态低通滤波器 `20kHz -> 180Hz -> -∞ dB` 彻底沉入静默 | 气闸门开启流程触发，制造极具震撼力的「真空失声」听觉分水岭 |
| `SFX_SUIT_BREATH_LOOP` | Act 02–07（EVA 全程） | 宇航服封闭面罩内的轻柔吸气/呼气循环声 | 头盔内部非空间化双耳近场（Head-Locked Binaural） | 极度克制的近麦呼吸质感 + 轻微面罩塑料空腔反射 | `RTPC_OxygenRatio` 与 `RTPC_Stress` 动态调节呼吸节奏（平时 14 次/分，低氧或黑障紧张时升至 24 次/分） |
| `SFX_SUIT_HEARTBEAT` | Act 02 黑障 / Act 03 末段 / Act 06 等信 / 低氧 | 压抑而温暖的胸腔骨传导心跳声 | 非空间化低频中心声道（`45Hz–95Hz` 骨传导质感） | 纯净双拍低频脉冲，无多余混响，避免干扰语音可读性 | 由 `RTPC_Stress` / `RTPC_O2Low` 触发淡入；Act 06 等待地球回信静默段轻柔托底 |
| `SFX_EVA_REGOLITH_STEP` | Act 04 全程 | 1/6G 月尘碎砾靴底踩踏挤压声（骨传导） | 附着于玩家双脚下方（带骨传导低通滤波） | **关键硬科幻细节**：外部真空无空气传声，脚步声通过 `LPF 320Hz` + 干燥颗粒碎裂共振模拟经靴底→宇航服→头盔传导的沉闷「咯吱」声 | 落地速度 `RTPC_LandingVelocity` 控制音量；1/6G 轻跃落地比平走略沉稳但无刺耳高频 |
| `SFX_EVA_O2_REFILL` | Act 04 | 墙式充氧桩气密卡扣合锁与高压充气嘶声 | 附着于 `BP_Oxygen_Station_Wall` 接口（3D HRTF） | 机械金属卡锁声（骨传导）+ 高压软管充气渐稳音 | 玩家接入充氧桩触发，充满至 100% 播放两声清脆确认提示音 |
| `SFX_RELAY_HARMONIC_LOCK` | Act 04 Node Alpha / Beta / Gamma | 中继塔校准杂波扫频 ➔ 清澈谐波锁相共振音 | 精确附着于当前中继塔核心 `SM_Hero_LunarRelay_Core`（强 3D 方向引导） | 失锁态为低沉脉冲白噪，随旋钮接近 L2 精准角度平滑插值为清澈的纯五度正弦泛音（`528Hz + 792Hz`） | `RTPC_AlignmentAccuracy`（0.0–1.0）实时驱动滤波与和声收敛；达 `0.95+` 触发锁相清越钟鸣 |
| `SFX_MAIL_LEVER_PULL` | Act 05 | 太空邮箱实体发射拉闸阻尼行程与光学脉冲发射 | 附着于 `SM_Hero_SpaceMailbox_Terminal` 拉闸与顶部发射穹顶 | 重金属棘轮摩擦 + 底部厚重机械落锁声 + 向上穿透的窄带高频光学蓄能升调 | `RTPC_LeverProgress`（0–1）驱动阻尼音高，拉满触发激光上行发射脉冲 |
| `SFX_COMMS_EARTH_STATIC` | Act 02 黑障 / Act 06 回信 / 结局 A | 深空无线电静电爆发、载波握手与延迟解码音 | 座舱中控扬声器 / 太空邮箱扬声器（3D HRTF 绑定） | 模拟短波频偏啸叫 + 8-bit 航空数据包解包滴答声 + 柔和脉冲白噪截断 | Act 02 随地球落山渐强后骤断；Act 06 接收地球回信前先响起清脆三联握手码再转为清晰人声 |
| `SFX_END_FLOODLIGHT_BOOM` | Act 07-B（月背守望） | 前哨站越冬发电机启动与外场泛光灯逐排合闸声 | 多点 3D 空间定位（由近及远沿 `BP_Outdoor_Floodlight_01` 依次延迟触发） | 舱内听到的地面低频继电器重击 + 远端变压器稳定低吟 | 结局 B 合闸后按 `0.45s` 间隔级联触发，营造整座基地苏醒的宏大空间感 |

> **工程集成说明**：所有声源在 Android ARM64 Vulkan 构建中严格限制最大并发语音数 `MaxChannels ≤ 24`，音频资源采用 ADPCM / Vorbis 流式或压缩内存格式，确保 PICO 4 Ultra 音频线程 CPU 占用低于 3%。实际音频打包与双耳 HRTF 听感验收当前标记为 `[PENDING WINDOWS EXECUTION]` 与 `[PENDING HEADSET TEST]`。
