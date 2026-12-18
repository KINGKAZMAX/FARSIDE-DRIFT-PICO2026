# FARSIDE DRIFT — NASA Artemis & SpaceX 官方影像视觉基准规范（Visual Reference Bible）

> **文档编号**：`docs/13_NASA_SPACEX_VISUAL_REFERENCE_BIBLE.md`  
> **视觉方向锁定**：所有月球背景、轨道地平线、着陆器、宇航服、舱内航电与空间 UI 设定，**严格对标 NASA 官方影像（Artemis / Orion / LRO / Apollo 70mm 实拍）与 SpaceX 官方工程影像（Starship HLS / Crew Dragon / Polaris Dawn EVA）**，杜绝赛博朋克霓虹滤镜、假雾气与夸张好莱坞特效。

---

## 一、背景与光学硬指标（严格对标 NASA LRO / Apollo / Orion 官方实拍）

| 视觉维度 | 严格对标的官方参考源 | UE 5.5 / PBR / 渲染约束 |
| :--- | :--- | :--- |
| **月表天空与星场动态范围** | NASA Apollo 11/17 Hasselblad 70mm 实拍 + NASA Artemis I Orion 绕月回传实拍 | **真空绝对黑天（Zero Atmosphere Scattering）**：强日光照射下的月表场景几乎无可见星点（曝光锁定高光月表）；仅在月背深阴影区或背光仰视时呈现克制、锐利的银河暗星场。严禁添加大气蓝雾或体积空气丁达尔光束。 |
| **月表地形与阴影反差** | NASA LRO（月球勘测轨道器）南极-艾特肯盆地（South Pole-Aitken Basin）高程与斜射光实拍 | **极低太阳高度角（8°–15°）掠射硬阴影**：永久阴影区（PSR）近乎纯黑，受光环形山边缘呈高反照率银灰/斜长岩质感，叠加细腻微陨坑与复古反射微尘高光（Lunar Regolith Opposition Surge）。 |
| **地出（Earthrise）与轨道弧线** | NASA Artemis I Orion 距离月球 130 km 实拍地月同框图 + SpaceX 猎鹰/星舰近地轨道实拍 | 地球呈现极锐利的薄蓝大气层边缘与真实云团反照率，尺寸按真实角直径克制呈现（约月球视直径 3.7 倍），不夸大成贴脸巨球。 |

---

## 二、载具、舱内航电与宇航服基准（严格对标 SpaceX Starship HLS / Crew Dragon / Polaris Dawn）

| 资产模块 | 严格对标的官方参考源 | 设计与材质细节 |
| :--- | :--- | :--- |
| **着陆器主体（Selene-HLS）** | **SpaceX Starship HLS** 官方月球着陆器渲染图 + NASA CLPS 工程蓝图 | 修长洁净的哑光白色热控涂层与 304L 拉丝不锈钢段、高位环形反推引擎口（减少着陆扬尘冲蚀）、工业极简接缝、伸缩式轻量化着陆腿与高置舱门升降系统、局部金色/银色 Kapton 多层隔热毯（MLI）。 |
| **座舱与空间 HUD** | **SpaceX Crew Dragon** 玻璃化极简驾驶舱 + **SpaceX Starship 实时遥测界面** | 哑光纯白/深碳灰复合舱壁、无杂乱彩灯的极简黑白高对比玻璃航电界面、细线条纯白/冰蓝/琥珀三色矢量轨道曲线与推力条；机械反推拉杆与物理保护盖兼顾 VR 双手柄实体触觉反馈。 |
| **月表 EVA 宇航服** | **SpaceX Polaris Dawn EVA Suit** + **NASA Artemis xEMU** 官方实拍 | 哑光工业白织物主躯干、深炭灰高机动肩肘膝风琴关节、低轮廓一体式曲面前视面罩（带金属镀铜/镀金抗眩光涂膜与内嵌极简 HUD 投影）、极简黑白任务臂章与精确热控背囊（PLSS）。 |
| **中继信标 & 太空邮箱** | **NASA JPL 深空网 / 月球核电池与通讯中继站** + **SpaceX Starlink 平面相控阵工业语言** | 哑光白陶瓷散热板 + 拉丝钛合金机身 + 折叠式高增益相控阵/网格抛物面天线 + 精确工业丝印编号（`RELAY-ALPHA` / `FARSIDE-MAILBOX-01`），仅在状态指示灯与矢量 CRT 上出现克制的琥珀/冰蓝/翠绿功能光。 |

---

## 三、Nano Banana 3 官方基准批次资产清单（`assets_nano3_nasa_spacex/`）

本批次严格基于上述 NASA + SpaceX 官方影像规范批量生成（10 张 16:9 高清图），用于：
1. 直接升级项目视觉基准板与 Figma Pro **Page 08｜NASA Artemis & SpaceX 官方影像基准资产集**；
2. 替换或强化 GitHub README、10 页路演 PPT、Vibe Lab 详情图的概念展示视觉；
3. 作为 Windows 端 UE 5.5 材质调优（月壤反照率、太阳光角度、无大气曝光曲线、座舱极简 HUD 着色器）的直接 Look-Dev 对标参考（所有概念资产与真实 UE 5.5 运行截图均保持严格区分标注）。
