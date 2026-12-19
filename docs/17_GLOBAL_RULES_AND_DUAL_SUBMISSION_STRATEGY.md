# 17 — PICO Space Program Global 官方规则核验与双作品冲奖战略（2026–2027）

> **调研来源**：交叉核验 `picospaceprogram.com`（首页 / Terms of Use / `setup/native-kotlin.md` / `setup/unity.md`）、`app.picospaceprogram.com`、`pico-space-program.devpost.com` 及 `/rules`、`developer.picoxr.com`、本机 PICO OS 6.3 SDK 文档库与 `pico-cli` 工具链。  
> **官方唯一提交入口**：https://pico-space-program.devpost.com/（**无需提交 Vibe Lab**）  
> **最终提交截止时间**：**`2027-02-01 12:00 PM PST`（北京时间 `2027-02-02 04:00 AM`）**  
> **官方 Discord（提交前必加）**：https://discord.gg/bzUNtFRZa6  
> **福利与 AI 积分 Portal（非参赛入口）**：https://app.picospaceprogram.com/

---

## 一、三大核心规则红线与高价值战略洞察

1. **【资格红线】法定居住地（Legal Residents）与跨国组队机制**
   - 全球赛（由德国 XR Bootcamp GmbH 主办、PICO 合作）官方直接合格地区为 **18+ 合法居民**：美国、加拿大（不含魁北克）、欧盟/EEA、英国、瑞士、土耳其及部分欧洲国家，**不含中国大陆**。
   - **合规参赛路径**：中国大陆不在全面制裁名单内：
     - **路径 A（跨国组队）**：邀请 1 名居住在美/英/欧/加（非魁北克）的 18+ 合作者担任 **Team Representative（队长/代表）**，中国大陆成员以 **Non-Eligible Team Member** 身份合法参战（现金奖发放给合格代表；非制裁地区成员可正常参与 Portal AI 积分福利）。
     - **路径 B（海外留学生合法居留身份）**：规则按**合法居住地**而非国籍认定；若团队成员系在美/英/欧/加合法居留的留学生，可直接个人参赛或担任队长；全员为高校学生/研究者可同时参评 **University Cup**。
2. **【奖项分级】主赛道 1st / 2nd 严禁既有项目 → 强烈建议“双作品拆分策略”**
   - 规则允许历史独立赛事获奖作品（《望宇逐月 Cosmic Embodiment》证书号 `2025238693`）重构移植参赛，但 **Track A & Track B 的 1st / 2nd 仅限 2026-11-18 后全新原创项目**！
   - Devpost 允许每队最多提交 **5 个实质性不同（substantially different）的作品**，因此最优解是**双作品双线出击**：
     - **作品 #1：`FARSIDE DRIFT`（UE 5.5 + OpenXR 移植重构版）** → 主攻 **Track B + `Best XR App Port`（$1,500 / $1,000）+ `Best Use of Agentic Workflow`（$1,500 / $1,000）+ Track B Honorable Mention（$1,000）+ `University Cup`**。
     - **作品 #2：`FARSIDE MISSION CONTROL`（将 100% 全新原创的 `companion_unity_spatial/` 独立成完整 Unity Spatial / PICO OS 6 应用，或另建 Track A Kotlin Native Spatial 应用）** → 100% 全新原创，**全面解锁 Track B 1st ($5,000) / 2nd ($2,000) 或 Track A 1st ($10,000) / 2nd ($5,000) 夺冠资格**，且天然原生兼容 **PICO OS 6 Emulator（No Headset Needed）**！
3. **【技术风控】UE 5.5 与 PICO OS 6 Emulator 兼容边界**
   - 全球赛主打 **No Headset Needed（PICO OS 6 Emulator 评审）**；PICO OS 6.3 官方已知问题标注 *"Some Unreal and Unity applications have compatibility issues"*，且模拟器**不支持** Foveated Rendering、Haptic Feedback、VST、Hand/Eye Tracking 等特性，PICO OS 6 官方 Unreal OpenXR 插件面向 **UE 5.6 / 5.7**。
   - **对策**：
     - 对 **作品 #1（UE 5.5）**：在 Windows 工作站打包 ARM64 Vulkan APK 并在 **PICO OS 6 Emulator** 上实测启动与核心流程，对 Foveation/Haptics 做好空/降级保护；必要时评估在 Windows 工作站升级至 UE 5.6/5.7 或以实机 + Emulator 双验证交付。
     - 对 **作品 #2（Unity Spatial / Kotlin Spatial）**：直接按官方 `https://picospaceprogram.com/setup/unity.md` 或 `native-kotlin.md` 标准管线构建，确保在 **PICO OS 6 Emulator** 零报错满帧运行、完美展示多窗口（Multiple Windows）+ Shared/Full Space 切换！

---

## 二、Devpost 官方奖金（33 项现金奖 = $51,000 USD）与四维评分（25% × 4）

| 类别 | 奖项明细（以 Devpost Official Rules 为准） | 适用项目 |
| :--- | :--- | :---: |
| **Track A: Native Spatial SDK (Kotlin)** | 1st `$10,000` / 2nd `$5,000` / 3rd–10th `$1,000 × 8`（共 `$23,000`） | 1st/2nd 仅全新 |
| **Track B: Unity & XR Track** *(允许 UE/Godot)* | 1st `$5,000` / 2nd `$2,000` / 3rd–10th `$1,000 × 8`（共 `$15,000`） | 1st/2nd 仅全新 |
| **Best Use of Frontier Models** | 1st `$1,500` / 2nd `$1,000` | 全新 & 既有 |
| **Best Use of Agentic Workflow** | 1st `$1,500` / 2nd `$1,000` | 全新 & 既有 |
| **Best Mobile App Port** | 1st `$1,500` / 2nd `$1,000` | 仅既有应用 |
| **Best XR App Port** | 1st `$1,500` / 2nd `$1,000` | 仅既有应用 |
| **University Cup** *(全员学生/研究者)* | `$1,000` / `$750` / `$550` / `$400` / `$300`（共 `$3,000`） | 全新 & 既有 |
| **Portal 叠加福利** (`app.picospaceprogram.com`) | 总计 `$100,000` Claude / Tripo / Visko AI Credits + Mac Mini + Top 20 圣何塞总决赛 | 福利全球非制裁区可领 |

**官方评审四维度（各 25%，满分 100）**：
1. **Innovation & Creativity (25%)**：概念原创性与空间能力运用（多窗口、透视、眼手交互、场景理解）。
2. **Spatial Experience Design (25%)**：空间用户旅程、直觉导航、新手引导与 3D 空间人体工学。
3. **Technical Implementation (25%)**：PICO Emulator / 真机稳定性与性能、SDK 规范及 **AI Agent + PICO CLI 工作流**。
4. **Polish & Presentation (25%)**：视听 UI 一致性、**< 3 分钟 YouTube 实机演示视频**（严禁概念片冒充实录）与可复现安装测试文档。

---

## 三、中国区 vs 全球赛提交要求对照（避坑清单）

- **无需 Vibe Lab ROW**：全球赛仅需提交 **Devpost**（含公开/授权 `@picospaceprogram-judge` 的 GitHub 仓库 + MIT `LICENSE` + GitHub Release 不可变 `.apk` + `< 3 min` 公开 YouTube 实录视频 + 3:2 ≤5MB 封面图 + 全英文 Story & Testing Instructions）。
- **若后续还想额外上架 Vibe Lab ROW（国际商店）**：须运行 `pico-cli setup --region row`（切勿 `--region us`）、登录 Global PICO 账号、保证应用默认 UI 与 `vibelab.yaml` 全英文、删除 `【PICO Space Program 参赛作品】` 中文前缀并删除 CN 专属键 `version.review_notes`。
