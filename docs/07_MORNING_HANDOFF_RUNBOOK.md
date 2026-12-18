# 07 — 09:00 截止前一键打通与最终提交操作手册（Morning Runbook）

> **赛事截止时间**：**2026 年 12 月 19 日 09:00（北京时间 UTC+8）**  
> **GitHub 公开仓库**：https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026  
> **Figma Pro 总控画板**：https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/

---

## 1. 截至目前（02:02 CST）已完成并验证的全部工作

| 类别 | 状态 | 实证路径 / 链接 |
| :--- | :---: | :--- |
| 设计圣经 & 7 幕双语剧本 | **DONE** | `docs/01_GAME_DESIGN_BIBLE.md`、`docs/02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md` |
| UE 5.5 + OpenXR C++ 模块（20 文件，5,853 行） | **DONE** | `ue_upgrade/Source/FarsideDriftCore/`（含 UE 5.5 原生 GPU 6 幕自动截屏 `FScreenshotRequest`） |
| 6 套 Windows 自动化与压测取证脚本（3,700+ 行） | **DONE** | `scripts/windows/00~05` + 一键总控 `RUN_ALL_ON_WINDOWS.ps1`（严格只读保护 `F:\` 原档） |
| 独立对抗首席审校（17 项缺陷全修） | **DONE** | `docs/06_PHASE1_ADVERSARIAL_AUDIT.md`（6 P0 + 7 P1 + 4 P2 实锤缺陷全部当场热修） |
| 曾获奖原作差异证明 & 开源 README | **DONE** | `docs/04_ITERATION_PROOF_AND_AWARD_HISTORY.md`、`README.md` |
| Vibe Lab 官方规范主视觉与详情概念图（7 张） | **DONE** | `vibelab/assets/*.jpg` + 根目录 `assets/*.jpg`（已通过 `sips` 像素与体积上限验真） |
| PICO CLI 1.0.0 中国区工具链 & `vibelab.yaml` | **DONE** | `pico-auth-cli-cn 0.1.26`、`pico-release-cli-cn 0.1.16`、根目录 `vibelab.yaml` |
| Figma Pro 团队全资产总控画板（6 页 17+ 张） | **DONE** | https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/（已逐页目检确认） |
| GitHub 公开仓库上线（零密钥泄露） | **DONE** | https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026 |

---

## 2. 当前真实阻塞原因（为什么未能越权自动完成剩余两步）

1. **Windows 台式机 `DESKTOP-CIOST8O` 未连入 SSH / Tailscale**
   - 截至 `02:00 CST`，Mac 侧 `tailscale status` 仅本机 `macbook-pro-34` 在线，`~/.ssh/config` 无 Windows 主机记录，且本机无 macOS 屏幕录制权限（严禁在无法截屏确认窗口时盲操作 UU 远程）。
2. **PICO 账号未完成本人短信/密码授权**
   - `ego` 浏览器 `p3` 仍停留在 `sso.picoxr.com`（需你本人输入 `+86` 手机号与短信验证码）；`pico-cli auth status` 为 `not_logged_in`。

---

## 3. 醒来后 09:00 前最短闭环执行步骤（推荐留足 90 分钟）

### 步骤 A：在 Windows 台式机（`DESKTOP-CIOST8O`）一键编译、出真 UE 5.5 截图并跑 30 分钟压测

打开 Windows **管理员 PowerShell**，直接粘贴运行（不修改 `F:\` 原档）：

```powershell
git clone https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026.git G:\PICO_Moon_2026\repo
cd G:\PICO_Moon_2026\repo\scripts\windows
powershell -ExecutionPolicy Bypass -File .\RUN_ALL_ON_WINDOWS.ps1 -BuildTarget All -BuildConfig Development -SoakMinutes 30
```

> 若希望交由 Mac 侧 Antigravity 远程接管后续迭代，先在 Windows 管理员 PowerShell 跑完 Mac 上的 `~/Documents/RIG/rig-setup.ps1`，再把 `RIG_USER` 和 `RIG_TS_IP` 发回对话即可。

运行完成后你会直接获得：
- **Win64 可玩程序**与 **PICO Android ARM64 Vulkan `.apk`**：`G:\PICO_Moon_2026\builds\`（附 `build_manifest.json` 真实 SHA-256）
- **30 分钟连续压测真报告**：`G:\PICO_Moon_2026\audit\SOAK_TEST_REPORT.md` 与 `soak_verdict.json`
- **真实 UE 5.5 GPU 渲染 6 幕实机图 + 实机桌面图 + 原始编译终端日志**：`G:\PICO_Moon_2026\audit\real_evidence\`

将实机截图放回 Mac 仓库的 `windows_evidence/screenshots/` 并替换 `assets/detail_01..04_*.jpg` 后，在 Mac 运行一行即可自动增量同步进 Figma Pro 第 6 页：
```bash
ego-browser nodejs < "/Users/mekzenx2/Documents/ChatGPT/PICO比赛/scripts/sync_to_figma_pro.mjs"
```

---

### 步骤 B：登录 PICO 账号并一键发布至 Vibe Lab

在 Mac 终端（或 Windows 终端安装 `@picoxr/pico-cli` 后）执行：

```bash
cd "/Users/mekzenx2/Documents/ChatGPT/PICO比赛"
# 1. 若有新提交的实机报告或代码调整，先推送到 GitHub 锁定最终 Commit SHA
git push origin main

# 2. 登录 PICO 中国区账号（打开弹出链接完成本人扫码/短信登录）
pico-cli auth login
pico-cli auth status --format json

# 3. 校验配置与资产、创建 Vibe Lab 云端草稿并写回 app.id
pico-cli tool exec pico-release --json add

# 4. 提交含 app.id 的 vibelab.yaml 到 GitHub（绝不提交 assets/ 和 .vibelab/）
git add vibelab.yaml && git commit -m "chore(vibelab): bind Vibe Lab app.id" && git push origin main

# 5. 保存草稿并获取 preview_url
pico-cli tool exec pico-release --json commit
```

打开终端返回的 `preview_url`，检查作品描述开头是否为 **`【PICO Space Program 参赛作品】`**，勾选平台协议后执行最终送审：
```bash
pico-cli tool exec pico-release --json push --wait --interval 10s --timeout 30m
```

---

### 步骤 C：官网提交确认（务必在 09:00 前完成！）

打开 `https://spaceprogram-cn.picoxr.com/` → 点击 **「提交作品」**，填写弹窗 4 项并点 **「确认提交」**：
- **手机号**：你报名时填写的 11 位手机号
- **作品名称**：`FARSIDE DRIFT`
- **对应 GitHub 链接**：`https://github.com/KINGKAZMAX/FARSIDE-DRIFT-PICO2026`
- **是否均已提交 Vibe Lab**：选择 **是**
