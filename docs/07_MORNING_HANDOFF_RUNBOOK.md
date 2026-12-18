# 07 — 晨间 / 截稿前冲刺接管手册（Morning & Pre-Deadline Takeoff Runbook）

> **最后更新**：`2026-12-19 03:06 UTC+8`  
> **官方硬截止时间**：**`2026-12-19 09:00:00 UTC+8`（北京时间）**  
> **公开 GitHub 仓库**：https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026  
> **在线 Figma Pro 看板**：https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/（Team：`作品集, Pro plan` / `01 工作项目`）  
> **静态验收状态**：`python3 scripts/verify_all_static.py` — **45/45 PASS（0 失败 / 0 警告 / 0 密钥与手机号泄露）**

---

## 一、已完成全部可自动化交付物（Mac + GitHub + Figma Pro 实测验真）

| 交付模块 | 当前真实状态 | 核心路径与核验证据 |
| :--- | :---: | :--- |
| **UE 5.5 + OpenXR C++ 核心模块** | **DONE（静态 45/45）**<br>`[PENDING WINDOWS EXECUTION]` | `ue_upgrade/Source/FarsideDriftCore/`（**22 份源码、7,411 LOC**，含 7 幕闭环、三联空间窗、1/6G EVA、3 中继信标、太空邮箱 T+1.28s、3 结局、CRC32 原子存档、30 分钟压测与原生 GPU 截屏、`FarsideVisualFXComponent`） |
| **自定义 UE 5.5 着色器与 Android 图标** | **DONE（静态验证）** | `ue_upgrade/Shaders/`（`FarsideHologramHUD.usf`、`FarsideComfortVignette.usf`）+ `ue_upgrade/Build/Android/res/drawable-*/icon.png`（6 档无模板自定义启动图标）+ `Android_OpenXR_Overrides.ini`（`V2.0.0`、ARM64 Vulkan、`vr.InstancedStereo=False`、单 APK） |
| **PICO Unity Spatial 伴生空间模块** | **DONE（静态验证）**<br>`[PENDING UNITY WINDOWS BUILD]` | `companion_unity_spatial/`（3 份 C# 含 Shared/Full Space 切换与 `XRInputDevice` 防冲突别名 + `FarsideLunarHologram.shader` Single-Pass Instanced Stereo） |
| **离线 7 幕交互 Demo + 10 页路演 PPT** | **DONE（Chromium 17 图实渲染）** | `demo/farside_drift_interactive_demo.html`（173 KB 零外链）、`demo/pitch_deck_10slides.html`（74 KB）、`figma_boards/wave2_captures/`（17 张 PNG） |
| **Nano Banana 3 资产库（含 NASA/SpaceX 官方基准）** | **DONE（35/35 零失败）** | `assets_nano3/`（15 张道具三视图 + 7 幕/三结局 + 400m 关卡图 + PBR 球）+ `assets_nano3_nasa_spacex/`（20 张严格对标 NASA Artemis/LRO & SpaceX Starship HLS/Dragon/Polaris 官方图，含 10 张零 Logo 深化包）+ `docs/media/`（9 张公开库无商标展示图） |
| **多轮对抗审计与合规文档体系** | **DONE（37 项真实缺陷/告警清零）** | `docs/01` ～ `docs/15`（Phase 1 审校修 17 项 + PICO OpenXR 调研修 4 项 + Wave 2 交叉审计修 11 项 + 合规守门员清零 5 项 WARN；全链路如实披露原作《望宇逐月》国际赛三等奖证书号 `2025238693`） |
| **Figma Pro 团队自动同步** | **43 张已同步 / 27 张待续传** | Page 01–08 已同步 43 张（目检 0 重叠）；余下 10 张 NASA/SpaceX Pack 2 + 17 张 Wave 2 截屏待收回 `ego-browser` 控制权后一键续传至 **70 张 / 9 页面** |
| **PICO CLI 中国区工具链 & `vibelab.yaml`** | **READY（待本人授权）** | `@picoxr/pico-cli@1.0.0` + `pico-release-cli-cn 0.1.16`；根目录 `vibelab.yaml` 已锁定 `FARSIDE DRIFT` / `V2.0.0` / `【PICO Space Program 参赛作品】` 前缀 + 7 项合规 JPG |

---

## 二、仅剩 2 个本人操作门禁即可 100% 闭环提交（务必在 09:00 前完成）

### 门禁 1：完成 PICO 账号授权并提交 Vibe Lab + 官网确认（约 2 分钟，可先于 Windows 执行保底！）
1. 在聊天框直接回复：**`重新发 PICO 授权，团队选 自*志（或另一团队名）`**（因前一次 10 分钟设备码已于 `03:05:41` 过期）。
2. Agent 会立刻生成全新 10 分钟 OAuth 链接并填好手机号，你点 **「获取验证码 → 登录 → 确认授权」**。
3. Agent 自动执行：
   - `pico-cli tool exec pico-release --json add` → 提交含 `app.id` 的 `vibelab.yaml` 至 GitHub → `commit` 生成 `preview_url`；
   - 打开 `preview_url` 供你勾选法律协议 → `push --wait` 提审 Vibe Lab；
   - 自动填写 `https://spaceprogram-cn.picoxr.com/` 「提交参赛作品」弹窗并提交确认，同时一键补齐 Figma Pro 剩余 27 张看板（达 70 张 / 9 页面）。

### 门禁 2：Windows RTX 4080 SUPER 台式机实机编译、30 分钟压测与真机截图（强烈建议，满足官方 30 分钟连续运行与安装包准入门槛）
1. 在 Windows 台式机（`DESKTOP-CIOST8O`）管理员 PowerShell 运行：
   ```powershell
   powershell -ExecutionPolicy Bypass -File "rig-setup.ps1"
   ```
   （确保 Tailscale 已登录 `KINGKAZMAX@` 且 `DESKTOP-CIOST8O` 出现在 `tailscale status`；或直接在 Windows 台式机运行单条总控命令）：
   ```powershell
   git clone https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026.git G:\PICO_Moon_2026\repo
   powershell -ExecutionPolicy Bypass -File G:\PICO_Moon_2026\repo\scripts\windows\RUN_ALL_ON_WINDOWS.ps1
   ```
2. **注意**：`RUN_ALL_ON_WINDOWS.ps1` 全程严格保持原始毕业设计路径 `F:\100_项目\...\SpaceVR_ShouBing` **100% 只读零修改**，仅在隔离目录 `G:\PICO_Moon_2026` 编译 Win64 + Android ARM64 Vulkan APK、执行 `aapt2` Manifest 自动体检、运行 30 分钟连续压测并抓取原生 UE GPU 截屏与桌面终端截屏。
3. 一旦 Tailscale 上线（Agent 每 15 分钟自动巡检或你回复通知），Agent 将远端接管跑通全流程，把真实 UE 5.5 截图替换至 `assets/detail_01..04`、同步 Figma Page 06 并覆写刷新 GitHub + Vibe Lab 终版！
