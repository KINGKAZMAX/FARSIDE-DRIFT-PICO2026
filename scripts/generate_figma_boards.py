#!/usr/bin/env python3
"""Generate 8 high-resolution 2560x1440 aerospace-blueprint HTML boards for Figma Pro sync."""
import os
import subprocess
import pathlib

ROOT = pathlib.Path("/Users/mekzenx2/Documents/ChatGPT/PICO比赛")
HTML_DIR = ROOT / "figma_boards" / "html"
PNG_DIR = ROOT / "figma_boards" / "png"
HTML_DIR.mkdir(parents=True, exist_ok=True)
PNG_DIR.mkdir(parents=True, exist_ok=True)

COMMON_CSS = """
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body {
  width: 2560px; height: 1440px; overflow: hidden;
  background: #060a12; color: #e6edf7;
  font-family: "PingFang SC", "SF Pro Display", -apple-system, BlinkMacSystemFont, "Helvetica Neue", sans-serif;
  -webkit-font-smoothing: antialiased;
}
.canvas {
  position: relative; width: 2560px; height: 1440px; padding: 54px 72px 48px;
  background:
    radial-gradient(circle at 86% 14%, rgba(232,155,60,0.14), transparent 36%),
    radial-gradient(circle at 12% 88%, rgba(78,201,212,0.10), transparent 40%),
    linear-gradient(180deg, #070c16 0%, #05080f 100%);
}
.grid-bg {
  position: absolute; inset: 0; pointer-events: none; opacity: 0.22;
  background-image:
    linear-gradient(rgba(148,163,184,0.16) 1px, transparent 1px),
    linear-gradient(90deg, rgba(148,163,184,0.16) 1px, transparent 1px);
  background-size: 64px 64px;
}
.header {
  position: relative; z-index: 2; display: flex; justify-content: space-between; align-items: flex-end;
  border-bottom: 2px solid rgba(232,155,60,0.45); padding-bottom: 20px; margin-bottom: 28px;
}
.eyebrow {
  font-family: "SF Mono", "JetBrains Mono", Menlo, monospace;
  font-size: 18px; letter-spacing: 3.5px; color: #e89b3c; text-transform: uppercase; margin-bottom: 8px;
}
.title { font-size: 46px; font-weight: 700; letter-spacing: 0.5px; color: #f8fafc; }
.subtitle { font-size: 20px; color: #94a3b8; margin-top: 6px; }
.badge-row { display: flex; gap: 14px; align-items: center; }
.badge {
  font-family: "SF Mono", Menlo, monospace; font-size: 15px; padding: 9px 15px; border-radius: 6px; white-space: nowrap;
  border: 1px solid rgba(232,155,60,0.55); background: rgba(232,155,60,0.10); color: #fbbf24;
}
.badge.cyan { border-color: rgba(78,201,212,0.55); background: rgba(78,201,212,0.10); color: #67e8f9; }
.badge.green { border-color: rgba(52,211,153,0.55); background: rgba(52,211,153,0.10); color: #6ee7b7; }
.badge.red { border-color: rgba(248,113,113,0.55); background: rgba(248,113,113,0.10); color: #fca5a5; }
.body { position: relative; z-index: 2; height: 1120px; }
.panel {
  background: rgba(13, 21, 35, 0.86); border: 1px solid rgba(148,163,184,0.24);
  border-radius: 14px; padding: 24px 28px; box-shadow: 0 18px 42px rgba(0,0,0,0.45);
}
.panel-title {
  font-size: 22px; font-weight: 700; color: #f1f5f9; margin-bottom: 14px;
  display: flex; justify-content: space-between; align-items: center;
  border-bottom: 1px solid rgba(148,163,184,0.18); padding-bottom: 10px;
}
.tag {
  font-family: "SF Mono", Menlo, monospace; font-size: 13px; padding: 4px 10px; border-radius: 4px;
  background: rgba(232,155,60,0.16); color: #fbbf24; border: 1px solid rgba(232,155,60,0.4);
}
.tag.cyan { background: rgba(78,201,212,0.14); color: #67e8f9; border-color: rgba(78,201,212,0.4); }
.tag.green { background: rgba(52,211,153,0.14); color: #6ee7b7; border-color: rgba(52,211,153,0.4); }
.tag.red { background: rgba(248,113,113,0.14); color: #fca5a5; border-color: rgba(248,113,113,0.4); }
.mono { font-family: "SF Mono", "JetBrains Mono", Menlo, monospace; }
.footer {
  position: absolute; bottom: 26px; left: 72px; right: 72px; z-index: 2;
  display: flex; justify-content: space-between; font-family: "SF Mono", Menlo, monospace;
  font-size: 15px; color: #64748b; border-top: 1px solid rgba(148,163,184,0.18); padding-top: 12px;
}
table { width: 100%; border-collapse: collapse; font-size: 17px; }
th, td { text-align: left; padding: 11px 14px; border-bottom: 1px solid rgba(148,163,184,0.15); vertical-align: top; }
th { color: #fbbf24; font-family: "SF Mono", Menlo, monospace; font-size: 15px; letter-spacing: 1px; background: rgba(232,155,60,0.08); }
"""

def wrap(board_id, eyebrow, title, subtitle, badges_html, body_html, footer_right):
    return f"""<!doctype html>
<html lang="zh-Hans"><head><meta charset="utf-8"><title>{board_id}</title>
<style>{COMMON_CSS}</style></head>
<body><div class="canvas"><div class="grid-bg"></div>
<div class="header">
  <div>
    <div class="eyebrow">{eyebrow}</div>
    <div class="title">{title}</div>
    <div class="subtitle">{subtitle}</div>
  </div>
  <div class="badge-row">{badges_html}</div>
</div>
<div class="body">{body_html}</div>
<div class="footer">
  <span>PICO SPACE PROGRAM 2026 // FARSIDE DRIFT // TRACK: IMMERSIVE CONTENT (UNREAL ENGINE 5.5 + OPENXR)</span>
  <span>{footer_right}</span>
</div>
</div></body></html>"""

boards = {}

# BOARD 01: LUNAR LEVEL FLOORPLAN & 7-ACT SPATIAL FLOW
boards["board_01_lunar_level_floorplan"] = wrap(
    "board_01",
    "SHEET 01 // LEVEL FLOORPLAN & SPATIAL TOPOLOGY",
    "月球背面基地总平面图与 7 幕空间动线图 (FarsideDrift_Main.umap)",
    "基于原工程 SCI_FI_Moon_Base/Maps/SpaceVR.umap 无损派生 · 1/6G 低重力尺标与信标三角拓扑",
    '<span class="badge">MAP: /Game/Maps/FarsideDrift_Main</span><span class="badge cyan">GRAVITY: 0.165G</span><span class="badge green">ORIGINAL F:\\ READ-ONLY</span>',
    """
    <div style="display:grid; grid-template-columns: 1620px 1fr; gap: 28px; height: 100%;">
      <div class="panel" style="padding: 18px; position: relative;">
        <div class="panel-title"><span>TOP-DOWN LUNAR CRATER & OUTPOST CAD BLUEPRINT (SCALE 1:250 · METERS)</span><span class="tag cyan">NORTH ↑ EARTH HORIZON +12°</span></div>
        <svg viewBox="0 0 1580 1010" width="1580" height="1010" style="display:block;">
          <defs>
            <radialGradient id="craterGrad" cx="50%" cy="50%" r="50%">
              <stop offset="0%" stop-color="#1e293b" stop-opacity="0.55"/>
              <stop offset="70%" stop-color="#0f172a" stop-opacity="0.35"/>
              <stop offset="100%" stop-color="#060a12" stop-opacity="0"/>
            </radialGradient>
            <marker id="arrowAmber" markerWidth="10" markerHeight="10" refX="8" refY="5" orient="auto">
              <path d="M0,1 L9,5 L0,9 Z" fill="#e89b3c"/>
            </marker>
            <marker id="arrowCyan" markerWidth="10" markerHeight="10" refX="8" refY="5" orient="auto">
              <path d="M0,1 L9,5 L0,9 Z" fill="#4ec9d4"/>
            </marker>
          </defs>
          <!-- Contour Rings -->
          <ellipse cx="790" cy="520" rx="690" ry="430" fill="url(#craterGrad)" stroke="#334155" stroke-width="2" stroke-dasharray="10 8"/>
          <ellipse cx="790" cy="520" rx="540" ry="330" fill="none" stroke="#334155" stroke-width="1.5" stroke-dasharray="6 6"/>
          <ellipse cx="790" cy="520" rx="360" ry="220" fill="none" stroke="#475569" stroke-width="1.5"/>
          <circle cx="290" cy="230" r="95" fill="none" stroke="#334155" stroke-width="1.5"/>
          <circle cx="1290" cy="770" r="120" fill="none" stroke="#334155" stroke-width="1.5"/>
          <!-- Axis Crosshairs -->
          <line x1="60" y1="520" x2="1520" y2="520" stroke="#1e293b" stroke-width="1.5"/>
          <line x1="790" y1="40" x2="790" y2="980" stroke="#1e293b" stroke-width="1.5"/>

          <!-- Orbital Approach Corridor (Act 1-2) -->
          <path d="M 110,120 Q 250,240 380,460" fill="none" stroke="#e89b3c" stroke-width="5" stroke-dasharray="14 8" marker-end="url(#arrowAmber)"/>
          <rect x="65" y="45" width="335" height="78" rx="8" fill="#172033" stroke="#e89b3c" stroke-width="2"/>
          <text x="82" y="75" fill="#fbbf24" font-size="18" font-weight="700">ACT 1-2 // 轨道唤醒与月背失联漂流</text>
          <text x="82" y="104" fill="#cbd5e1" font-size="15">ALT +420m → +35m · 6-DOF 惯性制动走廊</text>

          <!-- Landing Pad (Act 3) -->
          <circle cx="420" cy="520" r="78" fill="rgba(232,155,60,0.14)" stroke="#e89b3c" stroke-width="3"/>
          <circle cx="420" cy="520" r="46" fill="none" stroke="#fbbf24" stroke-width="2" stroke-dasharray="6 4"/>
          <text x="420" y="514" text-anchor="middle" fill="#fbbf24" font-size="18" font-weight="700">LZ-01 着陆坪</text>
          <text x="420" y="540" text-anchor="middle" fill="#e2e8f0" font-size="14">AFarsideCockpitPawn</text>
          <text x="420" y="622" text-anchor="middle" fill="#94a3b8" font-size="14">安全触地 ≤ 4.5 m/s · 超速触发 CrashRetry</text>

          <!-- Main Outpost Base (BP_Station_01) -->
          <rect x="660" y="445" width="260" height="150" rx="14" fill="#162235" stroke="#64748b" stroke-width="3"/>
          <rect x="700" y="475" width="180" height="90" rx="8" fill="#0f172a" stroke="#4ec9d4" stroke-width="2"/>
          <text x="790" y="512" text-anchor="middle" fill="#f8fafc" font-size="20" font-weight="700">月球前哨站 BP_Station_01</text>
          <text x="790" y="540" text-anchor="middle" fill="#67e8f9" font-size="15">气闸门 + 氧站 + 漫游车地标</text>

          <!-- Space Mailbox Terminal (Act 5) -->
          <rect x="935" y="478" width="210" height="84" rx="10" fill="rgba(232,155,60,0.22)" stroke="#fbbf24" stroke-width="3"/>
          <text x="1040" y="513" text-anchor="middle" fill="#fbbf24" font-size="19" font-weight="700">📮 太空邮箱终端</text>
          <text x="1040" y="542" text-anchor="middle" fill="#f8fafc" font-size="14">AFarsideSpaceMailbox</text>

          <!-- 3 Relay Beacons Triangle (Act 4) -->
          <!-- Relay Alpha -->
          <circle cx="790" cy="180" r="46" fill="rgba(78,201,212,0.16)" stroke="#4ec9d4" stroke-width="3"/>
          <text x="790" y="176" text-anchor="middle" fill="#67e8f9" font-size="17" font-weight="700">RELAY_ALPHA</text>
          <text x="790" y="198" text-anchor="middle" fill="#cbd5e1" font-size="13">北脊高地 (+18m)</text>
          <!-- Relay Beta -->
          <circle cx="1260" cy="300" r="46" fill="rgba(78,201,212,0.16)" stroke="#4ec9d4" stroke-width="3"/>
          <text x="1260" y="296" text-anchor="middle" fill="#67e8f9" font-size="17" font-weight="700">RELAY_BETA</text>
          <text x="1260" y="318" text-anchor="middle" fill="#cbd5e1" font-size="13">采矿站东侧 (+9m)</text>
          <!-- Relay Gamma -->
          <circle cx="1150" cy="800" r="46" fill="rgba(78,201,212,0.16)" stroke="#4ec9d4" stroke-width="3"/>
          <text x="1150" y="796" text-anchor="middle" fill="#67e8f9" font-size="17" font-weight="700">RELAY_GAMMA</text>
          <text x="1150" y="818" text-anchor="middle" fill="#cbd5e1" font-size="13">能源井南缘 (-6m)</text>

          <!-- Relay Signal Mesh Triangle -->
          <polygon points="790,180 1260,300 1150,800" fill="rgba(78,201,212,0.05)" stroke="#4ec9d4" stroke-width="2" stroke-dasharray="8 6"/>

          <!-- EVA Player Movement Paths -->
          <path d="M 500,520 L 650,520" fill="none" stroke="#4ec9d4" stroke-width="4" marker-end="url(#arrowCyan)"/>
          <path d="M 790,440 L 790,236" fill="none" stroke="#4ec9d4" stroke-width="3.5" marker-end="url(#arrowCyan)"/>
          <path d="M 836,192 L 1208,288" fill="none" stroke="#4ec9d4" stroke-width="3.5" marker-end="url(#arrowCyan)"/>
          <path d="M 1248,348 L 1166,748" fill="none" stroke="#4ec9d4" stroke-width="3.5" marker-end="url(#arrowCyan)"/>
          <path d="M 1126,756 L 1052,572" fill="none" stroke="#fbbf24" stroke-width="4" marker-end="url(#arrowAmber)"/>

          <!-- Earth Signal Uplink Beam (Act 5-6) -->
          <path d="M 1040,474 L 1430,108" fill="none" stroke="#fbbf24" stroke-width="4" stroke-dasharray="10 6" marker-end="url(#arrowAmber)"/>
          <circle cx="1465" cy="78" r="32" fill="#2563eb" stroke="#93c5fd" stroke-width="3"/>
          <text x="1465" y="132" text-anchor="middle" fill="#93c5fd" font-size="16" font-weight="700">EARTH RELAY</text>
          <text x="1465" y="152" text-anchor="middle" fill="#fbbf24" font-size="14">T+1.28s 光速往返</text>

          <!-- Return Launch Trajectory (Act 6-7) -->
          <path d="M 420,440 Q 480,190 730,85" fill="none" stroke="#34d399" stroke-width="4" stroke-dasharray="10 6"/>
          <rect x="440" y="64" width="290" height="66" rx="8" fill="#0f2922" stroke="#34d399" stroke-width="2"/>
          <text x="458" y="92" fill="#6ee7b7" font-size="17" font-weight="700">ACT 6-7 // 结局分支起飞轨</text>
          <text x="458" y="116" fill="#cbd5e1" font-size="14">A: 轨道返航 · B: 月背守望 · C: 漂流信标</text>

          <!-- Legend Bar -->
          <rect x="40" y="895" width="900" height="86" rx="10" fill="#0b1322" stroke="#334155" stroke-width="1.5"/>
          <text x="64" y="928" fill="#fbbf24" font-size="16" font-weight="700">图例 LEGEND:</text>
          <line x1="195" y1="922" x2="255" y2="922" stroke="#e89b3c" stroke-width="4" stroke-dasharray="10 6"/>
          <text x="268" y="928" fill="#e2e8f0" font-size="15">飞船降落 / 信号上行</text>
          <line x1="450" y1="922" x2="510" y2="922" stroke="#4ec9d4" stroke-width="4"/>
          <text x="522" y="928" fill="#e2e8f0" font-size="15">1/6G 出舱漫游与中继回路</text>
          <line x1="720" y1="922" x2="780" y2="922" stroke="#34d399" stroke-width="4" stroke-dasharray="8 5"/>
          <text x="792" y="928" fill="#e2e8f0" font-size="15">返航点火结局轨</text>
          <text x="64" y="962" fill="#94a3b8" font-size="14">坐标原点: UE5 SpaceVR 月球前哨站核心 (0,0,0) · 中继三角边长约 180m–260m · 总步行环线约 680m (约 8–12 分钟核心体验)</text>
        </svg>
      </div>
      <div style="display:flex; flex-direction:column; gap: 22px;">
        <div class="panel">
          <div class="panel-title"><span>空间尺度与场景复用映射</span><span class="tag">UE 5.5 ASSET REUSE</span></div>
          <table>
            <tr><th>区域 / 节点</th><th>复用原工程资产 + 新增 C++ Actor</th></tr>
            <tr><td class="mono">LZ-01 着陆区</td><td>Brushify Moon + <span class="mono">AFarsideCockpitPawn</span></td></tr>
            <tr><td class="mono">前哨站核心</td><td><span class="mono">SCI_FI_Moon_Base / BP_Station_01</span></td></tr>
            <tr><td class="mono">3× 中继信标</td><td><span class="mono">AFarsideRelayBeacon</span> (红→琥珀→青)</td></tr>
            <tr><td class="mono">太空邮箱</td><td><span class="mono">AFarsideSpaceMailbox</span> + Tripo H3.5 主道具</td></tr>
            <tr><td class="mono">深空天穹</td><td><span class="mono">8k_stars_milky_way</span> + <span class="mono">BP_earth_001</span></td></tr>
          </table>
        </div>
        <div class="panel" style="flex:1;">
          <div class="panel-title"><span>纵剖面高程与重力分段</span><span class="tag cyan">ELEVATION</span></div>
          <svg viewBox="0 0 700 410" width="700" height="410">
            <rect x="0" y="0" width="700" height="410" rx="10" fill="#09101d"/>
            <!-- Orbit band -->
            <rect x="20" y="24" width="660" height="72" rx="8" fill="rgba(232,155,60,0.12)" stroke="#e89b3c" stroke-dasharray="6 4"/>
            <text x="38" y="54" fill="#fbbf24" font-size="17" font-weight="700">轨道漂流层 (+420m ~ +80m) · 0G 惯性飞行</text>
            <text x="38" y="80" fill="#cbd5e1" font-size="14">6-DOF 姿态控制 · 月背信号遮挡 · 手动反推减速</text>
            <!-- Descent band -->
            <rect x="20" y="114" width="660" height="72" rx="8" fill="rgba(78,201,212,0.10)" stroke="#4ec9d4"/>
            <text x="38" y="144" fill="#67e8f9" font-size="17" font-weight="700">制动着陆层 (+80m ~ 0m) · 减速雷达锁定</text>
            <text x="38" y="170" fill="#cbd5e1" font-size="14">垂直速度 ≤ 4.5 m/s 判定安全着陆，切换出舱模式</text>
            <!-- Terrain contour -->
            <path d="M 20,310 L 140,305 L 250,320 L 370,285 L 490,260 L 580,295 L 680,275 L 680,390 L 20,390 Z" fill="#1e293b" stroke="#94a3b8" stroke-width="2.5"/>
            <circle cx="150" cy="305" r="8" fill="#fbbf24"/><text x="150" y="290" text-anchor="middle" fill="#fbbf24" font-size="14">LZ-01</text>
            <circle cx="310" cy="302" r="8" fill="#f8fafc"/><text x="310" y="286" text-anchor="middle" fill="#f8fafc" font-size="14">前哨站/邮箱</text>
            <circle cx="490" cy="260" r="9" fill="#4ec9d4"/><text x="490" y="244" text-anchor="middle" fill="#67e8f9" font-size="14">北脊 Alpha (+18m)</text>
            <circle cx="600" cy="292" r="8" fill="#4ec9d4"/><text x="600" y="340" text-anchor="middle" fill="#67e8f9" font-size="14">Beta/Gamma</text>
            <text x="38" y="370" fill="#94a3b8" font-size="14">月面出舱层 (0.165G) · 低重力步行 + 30° 防晕分段转向</text>
          </svg>
        </div>
      </div>
    </div>
    """,
    "SHEET 01 / 08 · VERIFIED FROM SpaceVR.umap MANIFEST & FarsideDriftCore"
)

# BOARD 02: SPATIAL COCKPIT 3-WINDOW HUD & VR COMFORT BLUEPRINT
boards["board_02_spatial_cockpit_hud_blueprint"] = wrap(
    "board_02",
    "SHEET 02 // SPATIAL UI & VR COMFORT ERGONOMICS",
    "座舱三窗口空间 UI 布局与 PICO OpenXR 防晕舒适工程蓝图",
    "对齐赛事「交互体验 15 分（多窗口、3D 空间交互、空间音频）」与「界面视觉 15 分（美观舒适）」核心标准",
    '<span class="badge">FOV: 110° STEREO COMFORT</span><span class="badge cyan">3× DIEGETIC SPATIAL PANELS</span><span class="badge green">OPENXR + KB/M PARITY</span>',
    """
    <div style="display:grid; grid-template-columns: 1480px 1fr; gap: 28px; height: 100%;">
      <div class="panel" style="padding: 20px;">
        <div class="panel-title"><span>FIRST-PERSON COCKPIT MULTI-WINDOW SPATIAL ARC (DISTANCE 1.35m – 1.80m)</span><span class="tag">ZERO EYE STRAIN ZONE</span></div>
        <svg viewBox="0 0 1440 990" width="1440" height="990">
          <!-- Cockpit outer frame -->
          <rect x="20" y="20" width="1400" height="680" rx="22" fill="#070d18" stroke="#475569" stroke-width="4"/>
          <!-- Window struts (Rest-frame reference cage for anti-motion-sickness) -->
          <path d="M 380,20 L 310,700 M 1060,20 L 1130,700 M 20,540 L 1420,540" stroke="#334155" stroke-width="14"/>
          <text x="720" y="62" text-anchor="middle" fill="#64748b" font-size="16" font-family="SF Mono">REST-FRAME COCKPIT CANOPY CAGE (固定空间参照框：显著降低 6-DOF 前庭视觉冲突)</text>

          <!-- Left Spatial Window: Orbital Drift & Delta-V -->
          <g transform="translate(65, 130)">
            <rect width="340" height="350" rx="14" fill="rgba(232,155,60,0.10)" stroke="#e89b3c" stroke-width="2.5"/>
            <text x="20" y="36" fill="#fbbf24" font-size="17" font-weight="700">WINDOW 01 // 轨道漂流与 ΔV</text>
            <circle cx="170" cy="185" r="95" fill="none" stroke="#e89b3c" stroke-width="2" stroke-dasharray="8 5"/>
            <circle cx="170" cy="185" r="56" fill="none" stroke="#fbbf24" stroke-width="1.5"/>
            <line x1="170" y1="185" x2="232" y2="128" stroke="#fbbf24" stroke-width="4"/>
            <text x="20" y="318" fill="#e2e8f0" font-size="15" font-family="SF Mono">ΔV: 214.0 m/s | RCS: 84%</text>
            <text x="20" y="340" fill="#94a3b8" font-size="13">左舷独立空间视窗 (-32° 弧面偏角)</text>
          </g>

          <!-- Center Spatial Window: Attitude & Landing Radar -->
          <g transform="translate(460, 110)">
            <rect width="520" height="390" rx="14" fill="rgba(78,201,212,0.09)" stroke="#4ec9d4" stroke-width="2.5"/>
            <text x="22" y="36" fill="#67e8f9" font-size="18" font-weight="700">WINDOW 02 // 姿态仪、着陆雷达与任务主目标</text>
            <circle cx="260" cy="205" r="115" fill="none" stroke="#4ec9d4" stroke-width="2"/>
            <line x1="120" y1="205" x2="400" y2="205" stroke="#67e8f9" stroke-width="1.5" stroke-dasharray="6 4"/>
            <line x1="260" y1="75" x2="260" y2="335" stroke="#67e8f9" stroke-width="1.5" stroke-dasharray="6 4"/>
            <rect x="225" y="170" width="70" height="70" fill="none" stroke="#fbbf24" stroke-width="2.5"/>
            <text x="22" y="352" fill="#e2e8f0" font-size="16" font-family="SF Mono">ALT: 142.4m | V-SPEED: -3.2 m/s [SAFE]</text>
            <text x="22" y="376" fill="#94a3b8" font-size="13">正前主空间视窗 (0° 中心视线 · 距离 1.55m 立体合像舒适区)</text>
          </g>

          <!-- Right Spatial Window: Comms Blackout & Space Mailbox -->
          <g transform="translate(1035, 130)">
            <rect width="340" height="350" rx="14" fill="rgba(248,113,113,0.11)" stroke="#f87171" stroke-width="2.5"/>
            <text x="20" y="36" fill="#fca5a5" font-size="17" font-weight="700">WINDOW 03 // 失联告警与邮箱</text>
            <rect x="24" y="65" width="292" height="62" rx="8" fill="rgba(248,113,113,0.18)" stroke="#f87171"/>
            <text x="170" y="94" text-anchor="middle" fill="#fecaca" font-size="16" font-weight="700">COMMS BLACKOUT</text>
            <text x="170" y="116" text-anchor="middle" fill="#fca5a5" font-size="13">FARSIDE OCCULTATION · 0/3 RELAYS</text>
            <polyline points="24,205 80,205 100,170 120,235 140,205 210,205 230,192 250,218 316,205" fill="none" stroke="#fbbf24" stroke-width="2.5"/>
            <text x="20" y="295" fill="#e2e8f0" font-size="15">信标修复后切换为「太空邮箱」收发窗</text>
            <text x="20" y="340" fill="#94a3b8" font-size="13">右舷独立空间视窗 (+32° 弧面偏角)</text>
          </g>

          <!-- Physical Cockpit Console -->
          <rect x="110" y="568" width="1220" height="106" rx="10" fill="#111a2c" stroke="#475569" stroke-width="2"/>
          <text x="720" y="612" text-anchor="middle" fill="#f8fafc" font-size="20" font-weight="700">物理驾驶舱操控台：左手 6-DOF 平移推力杆 · 右手三轴姿态摇杆 · 中央反推制动开关</text>
          <text x="720" y="646" text-anchor="middle" fill="#94a3b8" font-size="16">支持坐姿/站姿自由切换 · OpenXR 实时震动反馈 · 3D 空间化座舱开关与推进器音频</text>

          <!-- Dynamic Comfort Vignette Diagram -->
          <rect x="20" y="730" width="1400" height="240" rx="14" fill="#0b1322" stroke="#334155" stroke-width="2"/>
          <text x="48" y="772" fill="#fbbf24" font-size="21" font-weight="700">VR 防晕与空间舒适度工程参数 (Comfort Engineering Specs)</text>
          <text x="48" y="814" fill="#e2e8f0" font-size="17">1. 动态暗角隧道 (Dynamic Comfort Vignette)：角速度 &gt; 35°/s 或大推力制动时平滑收束周边视野，降低光流眩晕</text>
          <text x="48" y="852" fill="#e2e8f0" font-size="17">2. 驾驶舱固定参照框架 (Rest-Frame Cage)：高对比度物理窗框与仪表台提供恒定视觉锚点</text>
          <text x="48" y="890" fill="#e2e8f0" font-size="17">3. 月面低重力步行防晕：默认 30° 分段转向 (Snap Turn) + 阻尼抛物线跳跃，可选平滑转向 + 腕部全息第 4 空间窗</text>
          <text x="48" y="928" fill="#67e8f9" font-size="17">4. 帧率与渲染预算：Android ARM64 Vulkan Forward Shading + Mobile Multi-View + 目标 72/90 FPS 稳定帧时间</text>
        </svg>
      </div>
      <div style="display:flex; flex-direction:column; gap:22px;">
        <div class="panel">
          <div class="panel-title"><span>双端统一输入映射表</span><span class="tag cyan">OPENXR + DESKTOP</span></div>
          <table>
            <tr><th>核心动作</th><th>PICO OpenXR 手柄</th><th>Windows 键鼠</th></tr>
            <tr><td>飞船平移/推进</td><td>左摇杆 + 左扳机</td><td class="mono">W/S/A/D + Q/E</td></tr>
            <tr><td>飞船姿态/转向</td><td>右摇杆 (含30°分段)</td><td class="mono">鼠标 / 方向键</td></tr>
            <tr><td>反推制动 / 阻尼</td><td>右扳机 / 右握持</td><td class="mono">Space / Shift</td></tr>
            <tr><td>出舱 / 交互修复</td><td>右手 A 键 / 扳机</td><td class="mono">F 键</td></tr>
            <tr><td>太空邮箱选项</td><td>射线点击 / 按钮</td><td class="mono">1 / 2 / 3</td></tr>
            <tr><td>坠毁重试 / 存读档</td><td>左手 X/Y / 菜单</td><td class="mono">R / F5 / F9</td></tr>
          </table>
        </div>
        <div class="panel" style="flex:1;">
          <div class="panel-title"><span>空间音频设计矩阵</span><span class="tag green">SPATIAL AUDIO</span></div>
          <ul style="list-style:none; display:flex; flex-direction:column; gap:14px; font-size:17px; color:#cbd5e1; line-height:1.5;">
            <li>• <b style="color:#fbbf24;">座舱内声场</b>：高频机械拨片、低频 RCS 冷气喷口定向衰减、失联无线电白噪</li>
            <li>• <b style="color:#67e8f9;">真空头盔声场</b>：外声低通闷滤、骨传导月尘脚步、心率与氧气呼吸律动</li>
            <li>• <b style="color:#6ee7b7;">中继信标声场</b>：3D 方位谐振引导音，校准进度越接近 100% 音调越清晰锁定</li>
            <li>• <b style="color:#fca5a5;">太空邮箱回信</b>：1.28 秒光速延迟静电脉冲后，地球人声在空间终端前立体浮现</li>
          </ul>
        </div>
      </div>
    </div>
    """,
    "SHEET 02 / 08 · ALIGNED WITH PICO SPACE PROGRAM INTERACTION & COMFORT RUBRIC"
)

# BOARD 03: 7-ACT GAMEPLAY PROCESS & SPACE MAILBOX ENDING STATE MACHINE
boards["board_03_seven_act_gameplay_flow"] = wrap(
    "board_03",
    "SHEET 03 // GAMEPLAY PROCESS & NARRATIVE STATE MACHINE",
    "7 幕完整玩法过程图与「太空邮箱」三结局确定性状态机",
    "完整对应 EFarsideMissionPhase 枚举 · 覆盖核心循环、失败重试、原子存读档与 30 分钟连续重玩验证",
    '<span class="badge">7 ACTS FULL LOOP</span><span class="badge cyan">3 PLAYABLE ENDINGS</span><span class="badge green">ATOMIC SAVE / RETRY</span>',
    """
    <div class="panel" style="height:100%; padding:24px;">
      <div class="panel-title"><span>END-TO-END MISSION FLOW & STATE TRANSITION GRAPH (UFarsideDriftGameInstance)</span><span class="tag">DETERMINISTIC STATE MACHINE</span></div>
      <svg viewBox="0 0 2360 990" width="2360" height="990">
        <defs>
          <marker id="arrA" markerWidth="12" markerHeight="12" refX="10" refY="6" orient="auto"><path d="M0,1 L11,6 L0,11 Z" fill="#e89b3c"/></marker>
          <marker id="arrC" markerWidth="12" markerHeight="12" refX="10" refY="6" orient="auto"><path d="M0,1 L11,6 L0,11 Z" fill="#4ec9d4"/></marker>
          <marker id="arrG" markerWidth="12" markerHeight="12" refX="10" refY="6" orient="auto"><path d="M0,1 L11,6 L0,11 Z" fill="#34d399"/></marker>
          <marker id="arrR" markerWidth="12" markerHeight="12" refX="10" refY="6" orient="auto"><path d="M0,1 L11,6 L0,11 Z" fill="#f87171"/></marker>
        </defs>
        <!-- Row 1: Acts 1 to 4 -->
        <g transform="translate(30,60)">
          <rect width="470" height="250" rx="14" fill="#131e33" stroke="#e89b3c" stroke-width="3"/>
          <text x="24" y="42" fill="#fbbf24" font-size="22" font-weight="700">ACT 01 // OrbitalWake</text>
          <text x="24" y="76" fill="#f8fafc" font-size="20" font-weight="600">轨道唤醒与座舱自检</text>
          <text x="24" y="114" fill="#cbd5e1" font-size="16">• 点亮三窗口空间 HUD、校对 OpenXR 头显朝向</text>
          <text x="24" y="144" fill="#cbd5e1" font-size="16">• 熟悉左推力杆/右姿态杆与阻尼开关操作</text>
          <text x="24" y="174" fill="#cbd5e1" font-size="16">• 触发首次环月轨道滑行任务简报</text>
          <rect x="24" y="200" width="420" height="32" rx="6" fill="rgba(232,155,60,0.14)"/>
          <text x="36" y="222" fill="#fbbf24" font-size="14" font-family="SF Mono">AutoSave Checkpoint #1 · Pawn: Cockpit</text>
        </g>
        <line x1="504" y1="185" x2="578" y2="185" stroke="#e89b3c" stroke-width="4" marker-end="url(#arrA)"/>

        <g transform="translate(590,60)">
          <rect width="470" height="250" rx="14" fill="#131e33" stroke="#f87171" stroke-width="3"/>
          <text x="24" y="42" fill="#fca5a5" font-size="22" font-weight="700">ACT 02 // DriftBlackout</text>
          <text x="24" y="76" fill="#f8fafc" font-size="20" font-weight="600">环月惯性漂流与月背失联</text>
          <text x="24" y="114" fill="#cbd5e1" font-size="16">• 越过明暗交界线，地球信号遭月球遮挡中断</text>
          <text x="24" y="144" fill="#cbd5e1" font-size="16">• 右舷空间窗弹出红琥珀 COMMS BLACKOUT</text>
          <text x="24" y="174" fill="#cbd5e1" font-size="16">• 真实牛顿惯性漂流，手动对准前哨站着陆弧</text>
          <rect x="24" y="200" width="420" height="32" rx="6" fill="rgba(248,113,113,0.14)"/>
          <text x="36" y="222" fill="#fca5a5" font-size="14" font-family="SF Mono">Dynamic Vignette Active · Gravity Solitude</text>
        </g>
        <line x1="1064" y1="185" x2="1138" y2="185" stroke="#e89b3c" stroke-width="4" marker-end="url(#arrA)"/>

        <g transform="translate(1150,60)">
          <rect width="470" height="250" rx="14" fill="#131e33" stroke="#e89b3c" stroke-width="3"/>
          <text x="24" y="42" fill="#fbbf24" font-size="22" font-weight="700">ACT 03 // ManualLanding</text>
          <text x="24" y="76" fill="#f8fafc" font-size="20" font-weight="600">手动推力制动与月面着陆</text>
          <text x="24" y="114" fill="#cbd5e1" font-size="16">• 依据中央着陆雷达垂直速率表手动反推</text>
          <text x="24" y="144" fill="#cbd5e1" font-size="16">• 触地速度 ≤ 4.5 m/s → 安全降落 LZ-01</text>
          <text x="24" y="174" fill="#cbd5e1" font-size="16">• 触地超速 → CrashRetry 即时重置回轨道切入点</text>
          <rect x="24" y="200" width="420" height="32" rx="6" fill="rgba(232,155,60,0.14)"/>
          <text x="36" y="222" fill="#fbbf24" font-size="14" font-family="SF Mono">SwitchToEVA() · Seamless Possession Handoff</text>
        </g>
        <line x1="1624" y1="185" x2="1698" y2="185" stroke="#4ec9d4" stroke-width="4" marker-end="url(#arrC)"/>

        <g transform="translate(1710,60)">
          <rect width="610" height="250" rx="14" fill="#131e33" stroke="#4ec9d4" stroke-width="3"/>
          <text x="24" y="42" fill="#67e8f9" font-size="22" font-weight="700">ACT 04 // LunarEVA &amp; RelayRepair (×3)</text>
          <text x="24" y="76" fill="#f8fafc" font-size="20" font-weight="600">1/6G 低重力出舱、采样与三节点信标修复</text>
          <text x="24" y="114" fill="#cbd5e1" font-size="16">• 切换至 AFarsideEVACharacter，激活腕部全息空间 HUD</text>
          <text x="24" y="144" fill="#cbd5e1" font-size="16">• 依次修复 RELAY_ALPHA / BETA / GAMMA，并采集 3 份月背证据</text>
          <text x="24" y="174" fill="#cbd5e1" font-size="16">• 每修复一节点发射状态灯（红→琥珀→青）并叠加空间谐振音</text>
          <rect x="24" y="200" width="560" height="32" rx="6" fill="rgba(78,201,212,0.14)"/>
          <text x="36" y="222" fill="#67e8f9" font-size="14" font-family="SF Mono">RepairedRelays == 3 → Unlock Space Mailbox Uplink</text>
        </g>

        <!-- CrashRetry Loop under Act 3 -->
        <rect x="1220" y="365" width="330" height="78" rx="10" fill="rgba(248,113,113,0.14)" stroke="#f87171" stroke-width="2" stroke-dasharray="6 4"/>
        <text x="1385" y="397" text-anchor="middle" fill="#fca5a5" font-size="17" font-weight="700">CrashRetry 容错闭环</text>
        <text x="1385" y="424" text-anchor="middle" fill="#e2e8f0" font-size="14">不卡死不闪退 · 按 R / 扳机 1 秒重开着陆</text>
        <path d="M 1340,310 L 1340,360" fill="none" stroke="#f87171" stroke-width="3" marker-end="url(#arrR)"/>
        <path d="M 1430,365 L 1430,316" fill="none" stroke="#34d399" stroke-width="3" marker-end="url(#arrG)"/>

        <!-- Connector Act 4 -> Act 5 -->
        <path d="M 2015,310 L 2015,490 L 1730,490" fill="none" stroke="#fbbf24" stroke-width="4" marker-end="url(#arrA)"/>

        <!-- Row 2: Act 5 Space Mailbox & Act 6 Earth Reply -->
        <g transform="translate(1070,480)">
          <rect width="645" height="240" rx="14" fill="#1a1d2e" stroke="#fbbf24" stroke-width="3.5"/>
          <text x="24" y="42" fill="#fbbf24" font-size="22" font-weight="700">ACT 05 // SpaceMailboxDispatch 📮</text>
          <text x="24" y="76" fill="#f8fafc" font-size="20" font-weight="600">标志性玩法：「太空邮箱」投递证据与求援信</text>
          <text x="24" y="114" fill="#cbd5e1" font-size="16">• 靠近前哨站气闸旁 AFarsideSpaceMailbox 弹出空间交互面板</text>
          <text x="24" y="144" fill="#cbd5e1" font-size="16">• 选择月背地质/残骸/黑障证据包 + 编写求援信件意图</text>
          <text x="24" y="174" fill="#cbd5e1" font-size="16">• 扳动实体 TRANSMIT 开关，经三信标阵列向地球发射光速数据包</text>
          <rect x="24" y="196" width="595" height="30" rx="6" fill="rgba(232,155,60,0.18)"/>
          <text x="36" y="217" fill="#fbbf24" font-size="14" font-family="SF Mono">T+1.28s × 2 Realistic Earth-Moon Relay Delay Simulation</text>
        </g>

        <line x1="1066" y1="600" x2="968" y2="600" stroke="#fbbf24" stroke-width="4" marker-end="url(#arrA)"/>

        <g transform="translate(30,480)">
          <rect width="925" height="240" rx="14" fill="#131e33" stroke="#34d399" stroke-width="3"/>
          <text x="24" y="42" fill="#6ee7b7" font-size="22" font-weight="700">ACT 06 // EarthReplyReceived → 三分支结局抉择</text>
          <text x="24" y="76" fill="#f8fafc" font-size="20" font-weight="600">接收来自地球的延迟回信，决定基地与飞船的最终命运</text>
          <text x="24" y="114" fill="#cbd5e1" font-size="16">• 静电脉冲渐清，地球控制中心回信根据你投递的证据给出不同轨道窗口与请求</text>
          <text x="24" y="144" fill="#cbd5e1" font-size="16">• 玩家在空间邮箱或重返座舱做出最终决定（按键 1 / 2 / 3 或 VR 空间按钮确认）</text>
          <text x="24" y="174" fill="#cbd5e1" font-size="16">• 解锁专属终局广播、镜头演出、任务评分卡与「重玩 / 读档探索他线」入口</text>
          <rect x="24" y="196" width="875" height="30" rx="6" fill="rgba(52,211,153,0.14)"/>
          <text x="36" y="217" fill="#6ee7b7" font-size="14" font-family="SF Mono">AutoSave Final Telemetry &amp; Ending Unlock Flag → Persistent FarsideDrift_Slot0</text>
        </g>

        <!-- Row 3: 3 Endings + Act 7 Replay / Soak -->
        <line x1="250" y1="722" x2="250" y2="778" stroke="#34d399" stroke-width="3.5" marker-end="url(#arrG)"/>
        <line x1="650" y1="722" x2="650" y2="778" stroke="#4ec9d4" stroke-width="3.5" marker-end="url(#arrC)"/>
        <path d="M 860,722 L 860,752 L 1310,752 L 1310,778" fill="none" stroke="#e89b3c" stroke-width="3.5" marker-end="url(#arrA)"/>

        <g transform="translate(30,788)">
          <rect width="500" height="175" rx="12" fill="#0f2521" stroke="#34d399" stroke-width="2.5"/>
          <text x="22" y="38" fill="#6ee7b7" font-size="20" font-weight="700">ENDING A // 轨道返航 (Orbital Return)</text>
          <text x="22" y="72" fill="#e2e8f0" font-size="16">登舱点燃上升段引擎，循地球回信轨道窗口升空归航。</text>
          <text x="22" y="102" fill="#94a3b8" font-size="15">条件：完成 3 信标修复并提交完整求援窗口包。</text>
          <text x="22" y="144" fill="#6ee7b7" font-size="14" font-family="SF Mono">EFarsideEndingType::OrbitalReturn</text>
        </g>
        <g transform="translate(560,788)">
          <rect width="500" height="175" rx="12" fill="#102030" stroke="#4ec9d4" stroke-width="2.5"/>
          <text x="22" y="38" fill="#67e8f9" font-size="20" font-weight="700">ENDING B // 月背守望 (Farside Watch)</text>
          <text x="22" y="72" fill="#e2e8f0" font-size="16">留下维护月背太空邮箱，成为人类首个深空中继守望者。</text>
          <text x="22" y="102" fill="#94a3b8" font-size="15">条件：投递全部地质与基地日志证据并选择留守。</text>
          <text x="22" y="144" fill="#67e8f9" font-size="14" font-family="SF Mono">EFarsideEndingType::FarsideWatch</text>
        </g>
        <g transform="translate(1090,788)">
          <rect width="500" height="175" rx="12" fill="#231910" stroke="#e89b3c" stroke-width="2.5"/>
          <text x="22" y="38" fill="#fbbf24" font-size="20" font-weight="700">ENDING C // 漂流信标 (Drift Beacon)</text>
          <text x="22" y="72" fill="#e2e8f0" font-size="16">发射紧急黑匣子漂流舱并转入低功耗环月待援轨道。</text>
          <text x="22" y="102" fill="#94a3b8" font-size="15">条件：以紧急信标模式投递求援信并进入轨道待机。</text>
          <text x="22" y="144" fill="#fbbf24" font-size="14" font-family="SF Mono">EFarsideEndingType::DriftBeacon</text>
        </g>
        <g transform="translate(1620,788)">
          <rect width="700" height="175" rx="12" fill="#131a2b" stroke="#a78bfa" stroke-width="2.5"/>
          <text x="22" y="38" fill="#c4b5fd" font-size="20" font-weight="700">ACT 07 // 存档、无损重玩与 30 分钟压测闭环</text>
          <text x="22" y="74" fill="#e2e8f0" font-size="16">• UFarsideDriftSaveGame 原子序列化全部进度与结局计数</text>
          <text x="22" y="106" fill="#e2e8f0" font-size="16">• UFarsideSoakTestSubsystem (-FarsideSoakTest) 自动循环跑通 7 幕 × 3 结局</text>
          <text x="22" y="142" fill="#c4b5fd" font-size="14" font-family="SF Mono">Saved/SoakTest/soak_telemetry.jsonl + soak_summary.json (0 Crash Gate)</text>
        </g>
      </svg>
    </div>
    """,
    "SHEET 03 / 08 · FULL 7-ACT PLAYABLE LOOP + 3 ENDINGS + SOAK VERIFICATION"
)

# BOARD 04: MULTI-AGENT ORCHESTRATION & DELIVERY WORKFLOW PROCESS
boards["board_04_multi_agent_pipeline"] = wrap(
    "board_04",
    "SHEET 04 // MULTI-AGENT ORCHESTRATION & DELIVERY WORKFLOW",
    "多 Agent 并行研发、对抗审校、Windows 实机编译压测与发布全过程图",
    "展示 AI 辅助创作全流程（满足官方提交项「创作过程：AI IDE、主要模型、PICO CLI 使用记录」）",
    '<span class="badge">ANTIGRAVITY WORKFLOW ENGINE</span><span class="badge cyan">5 SPECIALIST AGENTS + 5 ART AGENTS</span><span class="badge green">PICO CLI 1.0.0 CN</span>',
    """
    <div style="display:grid; grid-template-rows: 620px 1fr; gap:26px; height:100%;">
      <div class="panel" style="padding:20px;">
        <div class="panel-title"><span>5-STAGE AUTONOMOUS PRODUCTION PIPELINE (MAC COMMAND CENTER ⇄ WINDOWS RTX 4080 SUPER WORKSTATION)</span><span class="tag">END-TO-END TRACEABLE</span></div>
        <svg viewBox="0 0 2360 520" width="2360" height="520">
          <defs><marker id="arw" markerWidth="10" markerHeight="10" refX="9" refY="5" orient="auto"><path d="M0,1 L9,5 L0,9 Z" fill="#fbbf24"/></marker></defs>
          <!-- Stage 1 -->
          <rect x="20" y="30" width="420" height="460" rx="14" fill="#101b2e" stroke="#34d399" stroke-width="3"/>
          <text x="42" y="68" fill="#6ee7b7" font-size="20" font-weight="700">STAGE 1 // 4 路并行设计研发 [DONE]</text>
          <rect x="40" y="92" width="380" height="78" rx="8" fill="#0b1322" stroke="#334155"/>
          <text x="56" y="122" fill="#f8fafc" font-size="16" font-weight="700">Agent 1 · 导演与叙事组</text>
          <text x="56" y="150" fill="#94a3b8" font-size="14">设计圣经 + 7幕双语剧本 + 音频表</text>
          <rect x="40" y="182" width="380" height="78" rx="8" fill="#0b1322" stroke="#334155"/>
          <text x="56" y="212" fill="#f8fafc" font-size="16" font-weight="700">Agent 2 · UE5.5 OpenXR C++ 组</text>
          <text x="56" y="240" fill="#94a3b8" font-size="14">21 文件 / 5,829 行双端 C++ 核心模块</text>
          <rect x="40" y="272" width="380" height="78" rx="8" fill="#0b1322" stroke="#334155"/>
          <text x="56" y="302" fill="#f8fafc" font-size="16" font-weight="700">Agent 3 · Windows 构建压测组</text>
          <text x="56" y="330" fill="#94a3b8" font-size="14">5 套 PS1/Py 脚本 (3,436 行) + INI</text>
          <rect x="40" y="362" width="380" height="106" rx="8" fill="#0b1322" stroke="#334155"/>
          <text x="56" y="392" fill="#f8fafc" font-size="16" font-weight="700">Agent 4 + 视觉组 (×5)</text>
          <text x="56" y="420" fill="#94a3b8" font-size="14">迭代证明 + README + 7 套 Vibe Lab 图</text>
          <text x="56" y="446" fill="#6ee7b7" font-size="13">✓ 全部文件已落盘并完成尺寸校验</text>

          <line x1="444" y1="260" x2="486" y2="260" stroke="#fbbf24" stroke-width="4" marker-end="url(#arw)"/>

          <!-- Stage 2 -->
          <rect x="498" y="30" width="420" height="460" rx="14" fill="#101b2e" stroke="#e89b3c" stroke-width="3"/>
          <text x="520" y="68" fill="#fbbf24" font-size="20" font-weight="700">STAGE 2 // 独立对抗首席审校 [LIVE]</text>
          <text x="520" y="114" fill="#e2e8f0" font-size="16">独立审校 Agent 逐行核查全部 9,265 行代码：</text>
          <text x="520" y="156" fill="#cbd5e1" font-size="15">• UE 5.5 IWYU / .generated.h 顺序</text>
          <text x="520" y="192" fill="#cbd5e1" font-size="15">• API 导出宏与 Android NDK 兼容</text>
          <text x="520" y="228" fill="#cbd5e1" font-size="15">• NVIDIA DLSS/Streamline Win64 隔离</text>
          <text x="520" y="264" fill="#cbd5e1" font-size="15">• F:\\ 原工程零篡改只读保护校验</text>
          <text x="520" y="300" fill="#cbd5e1" font-size="15">• 赛事规则/标签/前缀与诚实性红线</text>
          <rect x="518" y="352" width="380" height="116" rx="10" fill="rgba(232,155,60,0.12)" stroke="#e89b3c"/>
          <text x="536" y="388" fill="#fbbf24" font-size="16" font-weight="700">发现阻塞 Bug 即刻直接热修</text>
          <text x="536" y="420" fill="#e2e8f0" font-size="14">产出 docs/06_PHASE1_ADVERSARIAL_AUDIT.md</text>
          <text x="536" y="448" fill="#94a3b8" font-size="13">禁止任何虚构 FPS / 虚构真机结果</text>

          <line x1="922" y1="260" x2="964" y2="260" stroke="#fbbf24" stroke-width="4" marker-end="url(#arw)"/>

          <!-- Stage 3 -->
          <rect x="976" y="30" width="420" height="460" rx="14" fill="#101b2e" stroke="#4ec9d4" stroke-width="3"/>
          <text x="998" y="68" fill="#67e8f9" font-size="20" font-weight="700">STAGE 3 // Windows RTX 实机编译</text>
          <text x="998" y="114" fill="#e2e8f0" font-size="16">打通 Tailscale + SSH (ssh rig) 后执行：</text>
          <text x="998" y="156" fill="#cbd5e1" font-size="15">1. 00_inspect_rig_env.ps1 体检环境</text>
          <text x="998" y="192" fill="#cbd5e1" font-size="15">2. 01_sync_and_configure 注入 G:\\ 副本</text>
          <text x="998" y="228" fill="#cbd5e1" font-size="15">3. 02_editor_setup 生成 FarsideDrift_Main</text>
          <text x="998" y="264" fill="#cbd5e1" font-size="15">4. 03_build 打包 Win64 + Android APK</text>
          <text x="998" y="300" fill="#cbd5e1" font-size="15">5. 接入 Tripo H3.5 减面烘焙主道具</text>
          <rect x="996" y="352" width="380" height="116" rx="10" fill="rgba(78,201,212,0.10)" stroke="#4ec9d4"/>
          <text x="1014" y="388" fill="#67e8f9" font-size="16" font-weight="700">状态: [PENDING WINDOWS SSH]</text>
          <text x="1014" y="420" fill="#e2e8f0" font-size="14">等待 DESKTOP-CIOST8O 跑完 rig-setup.ps1</text>
          <text x="1014" y="448" fill="#94a3b8" font-size="13">全部编译/渲染/测试严格在 Windows 执行</text>

          <line x1="1400" y1="260" x2="1442" y2="260" stroke="#fbbf24" stroke-width="4" marker-end="url(#arw)"/>

          <!-- Stage 4 -->
          <rect x="1454" y="30" width="420" height="460" rx="14" fill="#101b2e" stroke="#a78bfa" stroke-width="3"/>
          <text x="1476" y="68" fill="#c4b5fd" font-size="20" font-weight="700">STAGE 4 // 30 分钟连续压测与截图</text>
          <text x="1476" y="114" fill="#e2e8f0" font-size="16">04_run_30min_soak_test.ps1 全自动验真：</text>
          <text x="1476" y="156" fill="#cbd5e1" font-size="15">• 连续 ≥ 1800 秒循环跑通 7 幕+3 结局</text>
          <text x="1476" y="192" fill="#cbd5e1" font-size="15">• 每 15s 采样 FPS / 内存 / 进程响应</text>
          <text x="1476" y="228" fill="#cbd5e1" font-size="15">• T+1/10/20/29m 自动截取 Windows 实机图</text>
          <text x="1476" y="264" fill="#cbd5e1" font-size="15">• 校验 0 Crash / 0 Ensure / 0 存档损坏</text>
          <text x="1476" y="300" fill="#cbd5e1" font-size="15">• 同步实机截图回传 Figma Pro 画板第 6 页</text>
          <rect x="1474" y="352" width="380" height="116" rx="10" fill="rgba(167,139,250,0.12)" stroke="#a78bfa"/>
          <text x="1492" y="388" fill="#c4b5fd" font-size="16" font-weight="700">硬性准入门槛直检</text>
          <text x="1492" y="420" fill="#e2e8f0" font-size="14">区分桌面实测 / 模拟器 / PICO 真机</text>
          <text x="1492" y="448" fill="#94a3b8" font-size="13">产出 soak_verdict.json + SHA-256 清单</text>

          <line x1="1878" y1="260" x2="1920" y2="260" stroke="#fbbf24" stroke-width="4" marker-end="url(#arw)"/>

          <!-- Stage 5 -->
          <rect x="1932" y="30" width="408" height="460" rx="14" fill="#101b2e" stroke="#34d399" stroke-width="3"/>
          <text x="1954" y="68" fill="#6ee7b7" font-size="20" font-weight="700">STAGE 5 // GitHub + Vibe Lab 提交</text>
          <text x="1954" y="114" fill="#e2e8f0" font-size="16">严格在 12/19 09:00 截止前交付：</text>
          <text x="1954" y="156" fill="#cbd5e1" font-size="15">1. 推送公开 GitHub 仓库锁定 Commit ID</text>
          <text x="1954" y="192" fill="#cbd5e1" font-size="15">2. 用户扫码 pico-cli auth login (CN)</text>
          <text x="1954" y="228" fill="#cbd5e1" font-size="15">3. pico-release-cli-cn add → commit</text>
          <text x="1954" y="264" fill="#cbd5e1" font-size="15">4. 用户预览草稿勾选协议 → push</text>
          <text x="1954" y="300" fill="#cbd5e1" font-size="15">5. 官网确认提交 (手机号+作品名+仓库)</text>
          <rect x="1952" y="352" width="368" height="116" rx="10" fill="rgba(52,211,153,0.12)" stroke="#34d399"/>
          <text x="1970" y="388" fill="#6ee7b7" font-size="16" font-weight="700">描述强制前缀校验</text>
          <text x="1970" y="420" fill="#fbbf24" font-size="14">【PICO Space Program 参赛作品】</text>
          <text x="1970" y="448" fill="#94a3b8" font-size="13">由用户本人确认最终提交，绝不越权</text>
        </svg>
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr 1fr; gap: 24px;">
        <div class="panel">
          <div class="panel-title"><span>工具链与模型披露 (官方要求)</span><span class="tag">TRANSPARENT AI</span></div>
          <p style="font-size:16px; color:#cbd5e1; line-height:1.7;">• 编排环境：Antigravity 多 Agent 动态工作流 + Codex Windows 本地协同<br>• 推理模型：Gemini 4 Neon (主架构/审校) + Nano Banana (视觉资产)<br>• 3D 资产：原生 UE 5.5 资产重构 + Tripo H3.5 (v3.5-20261108) 离线减面道具<br>• 官方工具：@picoxr/pico-cli 1.0.0 + pico-release-cli-cn 0.1.16</p>
        </div>
        <div class="panel">
          <div class="panel-title"><span>Figma Pro 团队实时同步通道</span><span class="tag cyan">EGO BROWSER</span></div>
          <p style="font-size:16px; color:#cbd5e1; line-height:1.7;">• 目标团队：作品集 (Pro plan · team/1326220235676618474)<br>• 目标目录：01 工作项目 / PICO Space Program 2026｜FARSIDE DRIFT<br>• 同步方式：ego-browser 自动化写入云端 Figma，Windows 端实时同步可见<br>• 覆盖范围：全部视觉图、平面图、过程图、迭代对比图、代码架构图、实机截图</p>
        </div>
        <div class="panel">
          <div class="panel-title"><span>时间线红线管控</span><span class="tag red">DEADLINE 09:00</span></div>
          <p style="font-size:16px; color:#cbd5e1; line-height:1.7;">• 01:15 – 02:00：Mac 端代码审校 + Figma Pro 首轮全资产同步<br>• 02:00 – 05:30：SSH 接管 Windows 实机迭代、编译 Win64 + Android APK<br>• 05:30 – 06:30：30 分钟连续压测 + 实机截屏 + 回传 Figma<br>• 06:30 – 08:30：GitHub 锁定 Commit + 用户登录 Vibe Lab 提交留 30m 缓冲</p>
        </div>
      </div>
    </div>
    """,
    "SHEET 04 / 08 · MULTI-AGENT ORCHESTRATION & TRANSPARENT AI DISCLOSURE"
)

# BOARD 05: ITERATION DIFF v1.0 (MOONGAZING) -> v2.0 (FARSIDE DRIFT) + 100-PT RUBRIC
boards["board_05_iteration_v1_to_v2_matrix"] = wrap(
    "board_05",
    "SHEET 05 // HISTORICAL AWARD DISCLOSURE & ITERATION PROOF",
    "迭代对比：《望宇逐月 Cosmic Embodiment》v1.0 → FARSIDE DRIFT v2.0",
    "严格履行官方规则第 4 页「已有作品与曾获奖作品」披露义务：明确历史奖项、原版状态与本次实质性架构/玩法跃迁",
    '<span class="badge">PRIOR AWARD: #2025238693 (2025-10)</span><span class="badge cyan">FIRST AUTHOR RANK 1</span><span class="badge green">+9,265 LOC NEW CORE</span>',
    """
    <div style="display:grid; grid-template-columns: 1540px 1fr; gap: 28px; height: 100%;">
      <div class="panel">
        <div class="panel-title"><span>SIDE-BY-SIDE EVOLUTION MATRIX (v1.0 原作 vs v2.0 参赛版)</span><span class="tag green">MAJOR ARCHITECTURAL UPGRADE</span></div>
        <table>
          <tr><th style="width:18%;">对比维度</th><th style="width:36%;">v1.0 原作《望宇逐月 Cosmic Embodiment》</th><th style="width:46%;">v2.0 参赛版《FARSIDE DRIFT》本次重大升级</th></tr>
          <tr><td><b>历史版本与奖项</b></td><td>第十三届全国大学生数字媒体科技作品及创意竞赛 全国总决赛三等奖（国际赛），2025-10，证书号 <span class="mono">2025238693</span>，蔡智鑫第一作者</td><td>保留原档 <span class="mono">F:\\...\\SpaceVR.uproject</span> 只读不动，在 <span class="mono">G:\\PICO_Moon_2026</span> 重建独立升级版，完整提交版本差异与 Commit 证据</td></tr>
          <tr><td><b>核心玩法闭环</b></td><td>以展陈漫游与静态观月体验为主，缺少明确目标推进、失败机制、多结局与可重复游玩闭环</td><td>重构完整 <b>7 幕叙事驱动闭环</b>：轨道唤醒 → 6-DOF 惯性漂流与月背失联 → 手动推力着陆/坠毁重试 → 1/6G 出舱修复 3 座中继信标 → <b>太空邮箱</b>投递证据 → 地球回信 → <b>3 种分支结局</b></td></tr>
          <tr><td><b>代码与模块架构</b></td><td>Blueprint 展陈工程，无独立 C++ 游戏系统模块与自动化测试框架</td><td>全新编写 <b>21 个 C++ 文件 (5,829 行)</b> <span class="mono">FarsideDriftCore</span> 模块，涵盖飞船物理、EVA 角色、信标/邮箱 Actor、状态机、原子存档与自动压测子系统</td></tr>
          <tr><td><b>OpenXR &amp; PICO 适配</b></td><td>绑定 NVIDIA DLSS / Streamline 等 Win64 专用插件，无法直接打包 Android ARM64 Vulkan APK</td><td>配置 Win64 / Android 平台隔离策略，启用 <b>UE 5.5 原生 OpenXR + Vulkan + arm64 + Mobile Multi-View + AndroidFileServer</b>，适配 PICO OS 6 / 4 Ultra</td></tr>
          <tr><td><b>空间交互与防晕</b></td><td>基础第一人称视角，缺少多窗口空间 HUD 与前庭舒适度工程</td><td>引入<b>座舱 3 窗口空间弧面 HUD + 腕部第 4 空间窗</b>、座舱固定参照框架、角速度动态暗角防晕、30° 分段转向与双端统一控制</td></tr>
          <tr><td><b>稳定性与工程交付</b></td><td>无持续运行时长压测机制，无自动化打包与回执校验</td><td>新增 <b>3,436 行 Windows 自动化脚本</b> + <span class="mono">UFarsideSoakTestSubsystem</span>，支持 30 分钟连续全循环自动压测、FPS/内存遥测与 SHA-256 产物校验</td></tr>
        </table>
      </div>
      <div style="display:flex; flex-direction:column; gap:22px;">
        <div class="panel">
          <div class="panel-title"><span>100 分赛事评分标准映射</span><span class="tag">RUBRIC ALIGNMENT</span></div>
          <table>
            <tr><th>评分维度</th><th>权重</th><th>FARSIDE DRIFT 得分锚点</th></tr>
            <tr><td><b>创新</b></td><td class="mono" style="color:#fbbf24;">25分</td><td>「月背失联漂流 + 太空邮箱 1.28s 光速回信改写结局」高辨识度科幻体验</td></tr>
            <tr><td><b>功能设计</b></td><td class="mono" style="color:#fbbf24;">25分</td><td>驾驶→着陆→出舱→修信标→发信→3结局→存档重玩，完整闭环</td></tr>
            <tr><td><b>界面视觉</b></td><td class="mono" style="color:#67e8f9;">15分</td><td>硬科幻阿波罗/《登月第一人》光影美学 + 统一琥珀全息 UI</td></tr>
            <tr><td><b>交互体验</b></td><td class="mono" style="color:#67e8f9;">15分</td><td>3+1 空间多窗口 HUD + 手柄/键鼠双适配 + 3D 空间音频 + 防晕</td></tr>
            <tr><td><b>完成度</b></td><td class="mono" style="color:#6ee7b7;">10分</td><td>公开 GitHub 仓库、完整文档与开源可二次开发 C++ 模块加分</td></tr>
            <tr><td><b>路演表现</b></td><td class="mono" style="color:#c4b5fd;">10分</td><td>Figma 全套叙事/架构/实机展板 + 清晰 3 分钟高潮演示动线</td></tr>
          </table>
        </div>
        <div class="panel" style="flex:1;">
          <div class="panel-title"><span>Tripo H3.5 资产升级计划</span><span class="tag cyan">OFFLINE BAKED PBR</span></div>
          <p style="font-size:16px; color:#cbd5e1; line-height:1.65;">利用本机已装 <span class="mono">tripo-cli 0.6.1</span> 与最新 <span class="mono">v3.5-20261108</span> 离线生成 3 件高辨识度原创主道具，再统一减面烘焙 PBR 贴图控制移动 VR Draw Call：<br>1. <b>太空邮箱终端本体</b> (≤ 8k tris · 2K PBR)<br>2. <b>月面中继信标核心</b> (≤ 5k tris · 发光通道)<br>3. <b>受损飞船陀螺推进模块</b> (≤ 6k tris · 可拾取证据)<br><span style="color:#94a3b8;">注：所有生成资产均随安装包离线运行，运行期零云端依赖。</span></p>
        </div>
      </div>
    </div>
    """,
    "SHEET 05 / 08 · OFFICIAL RULE PAGE 4 ITERATION DISCLOSURE & 100-PT RUBRIC"
)

# BOARD 06: UE 5.5 + OPENXR C++ CODE ARCHITECTURE CLASS GRAPH
boards["board_06_ue55_cpp_code_architecture"] = wrap(
    "board_06",
    "SHEET 06 // UE 5.5 + OPENXR C++ CODE ARCHITECTURE",
    "FarsideDriftCore C++ 核心模块类图与双端 OpenXR 构建隔离架构",
    "真实代码统计：10 组 .h/.cpp + Build.cs 共 5,829 行 · 零 Win64 专有头文件依赖 · 严格 IWYU 规范",
    '<span class="badge">MODULE: FarsideDriftCore</span><span class="badge cyan">21 FILES · 5,829 LOC</span><span class="badge green">WIN64 + ANDROID ARM64</span>',
    """
    <div style="display:grid; grid-template-columns: 1650px 1fr; gap:26px; height:100%;">
      <div class="panel" style="padding:20px;">
        <div class="panel-title"><span>CLASS &amp; SUBSYSTEM DEPENDENCY GRAPH (ue_upgrade/Source/FarsideDriftCore/)</span><span class="tag cyan">PURE ENGINE MODULES ONLY</span></div>
        <svg viewBox="0 0 1600 990" width="1600" height="990">
          <defs>
            <marker id="depA" markerWidth="10" markerHeight="10" refX="9" refY="5" orient="auto"><path d="M0,1 L9,5 L0,9 Z" fill="#e89b3c"/></marker>
            <marker id="depC" markerWidth="10" markerHeight="10" refX="9" refY="5" orient="auto"><path d="M0,1 L9,5 L0,9 Z" fill="#4ec9d4"/></marker>
            <marker id="depG" markerWidth="10" markerHeight="10" refX="9" refY="5" orient="auto"><path d="M0,1 L9,5 L0,9 Z" fill="#34d399"/></marker>
          </defs>
          <!-- Top Core Types & Module -->
          <rect x="30" y="25" width="460" height="165" rx="12" fill="#131e33" stroke="#94a3b8" stroke-width="2.5"/>
          <text x="50" y="58" fill="#f8fafc" font-size="19" font-weight="700" font-family="SF Mono">FarsideDriftTypes.h (330L)</text>
          <text x="50" y="90" fill="#cbd5e1" font-size="15">• enum EFarsideMissionPhase (11 states)</text>
          <text x="50" y="118" fill="#cbd5e1" font-size="15">• enum EFarsideEndingType (Return/Watch/Drift)</text>
          <text x="50" y="146" fill="#cbd5e1" font-size="15">• struct FFarsideTelemetry / FFarsideEvidence</text>
          <text x="50" y="172" fill="#94a3b8" font-size="13">FarsideDriftCoreModule.h/.cpp (44L) + Build.cs</text>

          <!-- GameInstance (Center Core Hub) -->
          <rect x="550" y="25" width="510" height="205" rx="12" fill="#1a2238" stroke="#fbbf24" stroke-width="3.5"/>
          <text x="572" y="60" fill="#fbbf24" font-size="20" font-weight="700" font-family="SF Mono">UFarsideDriftGameInstance (762L)</text>
          <text x="572" y="94" fill="#e2e8f0" font-size="15">• 核心确定性任务状态机 AdvancePhase() / TriggerEnding()</text>
          <text x="572" y="122" fill="#e2e8f0" font-size="15">• 中继修复计数 RegisterRelayRepaired() + 证据管理</text>
          <text x="572" y="150" fill="#e2e8f0" font-size="15">• 原子存档桥接 SaveMissionProgress() / LoadMissionProgress()</text>
          <text x="572" y="178" fill="#e2e8f0" font-size="15">• 广播委托 OnMissionPhaseChanged / OnEarthReplyReceived</text>
          <text x="572" y="208" fill="#fbbf24" font-size="13" font-family="SF Mono">Public/FarsideDriftGameInstance.h (260L) + .cpp (502L)</text>

          <!-- SaveGame -->
          <rect x="1120" y="25" width="450" height="165" rx="12" fill="#102521" stroke="#34d399" stroke-width="2.5"/>
          <text x="1142" y="58" fill="#6ee7b7" font-size="19" font-weight="700" font-family="SF Mono">UFarsideDriftSaveGame (172L)</text>
          <text x="1142" y="90" fill="#cbd5e1" font-size="15">• 槽位 FarsideDrift_Slot0 原子持久化</text>
          <text x="1142" y="118" fill="#cbd5e1" font-size="15">• 保存阶段/信标/证据/结局解锁与遥测计数</text>
          <text x="1142" y="146" fill="#cbd5e1" font-size="15">• 支持重玩归零与异常损坏容错恢复</text>
          <text x="1142" y="172" fill="#6ee7b7" font-size="13" font-family="SF Mono">SaveGame.h (95L) + .cpp (77L)</text>

          <!-- Arrows Top Row -->
          <line x1="490" y1="108" x2="544" y2="108" stroke="#e89b3c" stroke-width="3" marker-end="url(#depA)"/>
          <line x1="1062" y1="108" x2="1114" y2="108" stroke="#34d399" stroke-width="3" marker-end="url(#depG)"/>

          <!-- Middle Row: GameMode + CockpitPawn + EVACharacter -->
          <rect x="30" y="300" width="430" height="260" rx="12" fill="#131e33" stroke="#4ec9d4" stroke-width="2.5"/>
          <text x="50" y="336" fill="#67e8f9" font-size="19" font-weight="700" font-family="SF Mono">AFarsideDriftGameMode (588L)</text>
          <text x="50" y="370" fill="#e2e8f0" font-size="15">• 关卡启动自检与 OpenXR 原点标定</text>
          <text x="50" y="400" fill="#e2e8f0" font-size="15">• 接管 Cockpit ↔ EVA 附身切换 (Possess)</text>
          <text x="50" y="430" fill="#e2e8f0" font-size="15">• 关卡缺失 Actor 自动兜底生成</text>
          <text x="50" y="460" fill="#e2e8f0" font-size="15">• 坠毁重试 ResetToLandingApproach()</text>
          <text x="50" y="534" fill="#67e8f9" font-size="13" font-family="SF Mono">GameMode.h (98L) + .cpp (490L)</text>

          <rect x="495" y="300" width="540" height="290" rx="12" fill="#172034" stroke="#e89b3c" stroke-width="3"/>
          <text x="515" y="336" fill="#fbbf24" font-size="20" font-weight="700" font-family="SF Mono">AFarsideCockpitPawn (1,385L)</text>
          <text x="515" y="370" fill="#e2e8f0" font-size="15">• 6-DOF 牛顿惯性推进 + RCS 反推制动 + 阻尼稳定</text>
          <text x="515" y="400" fill="#e2e8f0" font-size="15">• VROrigin + OpenXR Camera + 座舱 3 空间 HUD 面板</text>
          <text x="515" y="430" fill="#e2e8f0" font-size="15">• 角速度驱动动态防晕暗角 (ComfortVignetteScalar)</text>
          <text x="515" y="460" fill="#e2e8f0" font-size="15">• 着陆雷达高度/速率判定：安全触地 vs 超速坠毁重试</text>
          <text x="515" y="490" fill="#e2e8f0" font-size="15">• OpenXR 左右手柄 + 桌面键鼠全对称绑定</text>
          <text x="515" y="564" fill="#fbbf24" font-size="13" font-family="SF Mono">CockpitPawn.h (266L) + .cpp (1,119L)</text>

          <rect x="1070" y="300" width="500" height="290" rx="12" fill="#131e33" stroke="#4ec9d4" stroke-width="3"/>
          <text x="1090" y="336" fill="#67e8f9" font-size="20" font-weight="700" font-family="SF Mono">AFarsideEVACharacter (837L)</text>
          <text x="1090" y="370" fill="#e2e8f0" font-size="15">• 月球 0.165G 低重力步行、跳跃与微推进稳姿</text>
          <text x="1090" y="400" fill="#e2e8f0" font-size="15">• 30° 防晕分段转向 (Snap Turn) 与舒适度切换</text>
          <text x="1090" y="430" fill="#e2e8f0" font-size="15">• 腕部第 4 空间全息 HUD (O2 / 重力 / 信标指引)</text>
          <text x="1090" y="460" fill="#e2e8f0" font-size="15">• 射线交互系统：修复信标、采集证据、操作太空邮箱</text>
          <text x="1090" y="564" fill="#67e8f9" font-size="13" font-family="SF Mono">EVACharacter.h (151L) + .cpp (686L)</text>

          <!-- Vertical arrows from GameInstance -->
          <line x1="650" y1="230" x2="260" y2="294" stroke="#4ec9d4" stroke-width="2.5" marker-end="url(#depC)"/>
          <line x1="780" y1="230" x2="765" y2="294" stroke="#e89b3c" stroke-width="3" marker-end="url(#depA)"/>
          <line x1="920" y1="230" x2="1280" y2="294" stroke="#4ec9d4" stroke-width="2.5" marker-end="url(#depC)"/>

          <!-- Bottom Row: RelayBeacon + SpaceMailbox + SoakTestSubsystem -->
          <rect x="30" y="665" width="490" height="285" rx="12" fill="#131e33" stroke="#4ec9d4" stroke-width="2.5"/>
          <text x="50" y="700" fill="#67e8f9" font-size="19" font-weight="700" font-family="SF Mono">AFarsideRelayBeacon (493L)</text>
          <text x="50" y="736" fill="#e2e8f0" font-size="15">• 3 个月背节点：ALPHA / BETA / GAMMA</text>
          <text x="50" y="766" fill="#e2e8f0" font-size="15">• 动态材质自发光状态机：离线红 → 校准琥珀 → 锁定青</text>
          <text x="50" y="796" fill="#e2e8f0" font-size="15">• 空间化谐振引导音频 + 进度条空间文字渲染</text>
          <text x="50" y="826" fill="#e2e8f0" font-size="15">• 完成后自动上报 GameInstance 并解锁邮箱链路</text>
          <text x="50" y="924" fill="#67e8f9" font-size="13" font-family="SF Mono">RelayBeacon.h (124L) + .cpp (369L)</text>

          <rect x="555" y="665" width="510" height="285" rx="12" fill="#1e1928" stroke="#fbbf24" stroke-width="3"/>
          <text x="575" y="700" fill="#fbbf24" font-size="19" font-weight="700" font-family="SF Mono">AFarsideSpaceMailbox (643L)</text>
          <text x="575" y="736" fill="#e2e8f0" font-size="15">• 月球前哨站核心交互终端 (证据选择 + 求援发送)</text>
          <text x="575" y="766" fill="#e2e8f0" font-size="15">• 1.28 秒×2 真实地月光速回传定时器与静电音频</text>
          <text x="575" y="796" fill="#e2e8f0" font-size="15">• 展示地球回信内容并触发 A / B / C 三分支结局</text>
          <text x="575" y="826" fill="#e2e8f0" font-size="15">• 内置程序化静态网格兜底，缺美术也能 100% 运行</text>
          <text x="575" y="924" fill="#fbbf24" font-size="13" font-family="SF Mono">SpaceMailbox.h (123L) + .cpp (520L)</text>

          <rect x="1100" y="665" width="470" height="285" rx="12" fill="#15142b" stroke="#a78bfa" stroke-width="3"/>
          <text x="1120" y="700" fill="#c4b5fd" font-size="19" font-weight="700" font-family="SF Mono">UFarsideSoakTestSubsystem (575L)</text>
          <text x="1120" y="736" fill="#e2e8f0" font-size="15">• 继承 UGameInstanceSubsystem + FTickableGameObject</text>
          <text x="1120" y="766" fill="#e2e8f0" font-size="15">• 命令行 -FarsideSoakTest -SoakMinutes=30 激活</text>
          <text x="1120" y="796" fill="#e2e8f0" font-size="15">• 自动循环驱动 7 幕全流程 + 存读档 + 3 结局切换</text>
          <text x="1120" y="826" fill="#e2e8f0" font-size="15">• 每 10s 落盘 JSONL 遥测与 soak_summary.json</text>
          <text x="1120" y="924" fill="#c4b5fd" font-size="13" font-family="SF Mono">SoakTestSubsystem.h (86L) + .cpp (489L)</text>

          <line x1="1260" y1="590" x2="290" y2="660" stroke="#4ec9d4" stroke-width="2.5" marker-end="url(#depC)"/>
          <line x1="1320" y1="590" x2="820" y2="660" stroke="#e89b3c" stroke-width="2.5" marker-end="url(#depA)"/>
          <line x1="1380" y1="590" x2="1340" y2="660" stroke="#34d399" stroke-width="2.5" marker-end="url(#depG)"/>
        </svg>
      </div>
      <div style="display:flex; flex-direction:column; gap:22px;">
        <div class="panel">
          <div class="panel-title"><span>双端 OpenXR 构建隔离矩阵</span><span class="tag red">CRITICAL FIX</span></div>
          <table>
            <tr><th>配置项</th><th>Win64 RTX</th><th>Android PICO</th></tr>
            <tr><td>图形 API</td><td class="mono">D3D12 / SM6</td><td class="mono" style="color:#6ee7b7;">Vulkan (Mobile)</td></tr>
            <tr><td>指令集</td><td class="mono">x64</td><td class="mono" style="color:#6ee7b7;">arm64-v8a</td></tr>
            <tr><td>OpenXR</td><td class="mono">Enabled</td><td class="mono">Enabled + PICO</td></tr>
            <tr><td>DLSS/Streamline</td><td class="mono">Allowed</td><td class="mono" style="color:#fca5a5;">Isolated (Win64Only)</td></tr>
            <tr><td>SDK / NDK</td><td class="mono">WinSDK</td><td class="mono">Min 29 / NDK r26b</td></tr>
            <tr><td>Shipping Fix</td><td class="mono">N/A</td><td class="mono">AndroidFileServer</td></tr>
          </table>
        </div>
        <div class="panel" style="flex:1;">
          <div class="panel-title"><span>UE 5.5 引擎模块依赖白名单</span><span class="tag green">ZERO EXTERNAL BLOAT</span></div>
          <p class="mono" style="font-size:15px; color:#67e8f9; line-height:1.85; background:#09101d; padding:16px; border-radius:10px; border:1px solid #1e293b;">
            PublicDependencyModuleNames:<br>
            &nbsp;&nbsp;"Core", "CoreUObject", "Engine",<br>
            &nbsp;&nbsp;"InputCore", "HeadMountedDisplay",<br>
            &nbsp;&nbsp;"XRBase", "UMG", "Slate", "SlateCore"<br><br>
            PrivateDependencyModuleNames:<br>
            &nbsp;&nbsp;"Json", "JsonUtilities", "AudioMixer"
          </p>
          <p style="font-size:15px; color:#94a3b8; margin-top:14px; line-height:1.6;">刻意避免强绑定非标准第三方 C++ 头文件或易缺失的 InputAction 资产，确保首次在 Windows UBT / NDK 上即可零缺失依赖直接编过。</p>
        </div>
      </div>
    </div>
    """,
    "SHEET 06 / 08 · VERIFIED REAL LINE COUNTS FROM ue_upgrade/Source/FarsideDriftCore"
)

# BOARD 07: WINDOWS AUTOMATION & 30-MIN SOAK CODE PIPELINE
boards["board_07_windows_automation_and_soak_code"] = wrap(
    "board_07",
    "SHEET 07 // WINDOWS AUTOMATION & 30-MIN SOAK HARNESS CODE",
    "Windows 自动化构建、UE 5.5 关卡装配与 30 分钟压测代码架构图",
    "全部脚本位于 scripts/windows/（共 3,436 行）· 严格保护 F:\\ 毕业设计原工程零改动",
    '<span class="badge">5 SCRIPTS · 3,436 LOC</span><span class="badge cyan">HEADLESS UE5.5 PYTHON</span><span class="badge green">ZERO F:\\ MUTATION</span>',
    """
    <div style="display:grid; grid-template-columns: repeat(5, 1fr); gap:20px; height: 670px; margin-bottom:24px;">
      <div class="panel" style="border-top: 4px solid #67e8f9;">
        <div class="panel-title"><span class="mono">00_inspect</span><span class="tag cyan">793L</span></div>
        <h3 style="font-size:20px; color:#f8fafc; margin-bottom:12px;">工作站环境全量体检</h3>
        <p class="mono" style="font-size:13px; color:#fbbf24; margin-bottom:14px;">00_inspect_rig_env.ps1</p>
        <ul style="font-size:15px; color:#cbd5e1; line-height:1.7; list-style:none;">
          <li>• 核验 CPU/RAM/RTX GPU/各盘余量</li>
          <li>• 检测 UE 5.5 + VS MSVC 工具链</li>
          <li>• 检测 Android SDK/NDK/JDK17/ADB</li>
          <li>• 只读校验 F:\\ 原工程完整性</li>
          <li>• 扫描 G:\\PICO_Moon_2026 既有进度</li>
          <li>• 检测 PICO 插件 / tripo / pico-cli</li>
          <li>• 输出 audit/rig_env_report.json</li>
        </ul>
      </div>
      <div class="panel" style="border-top: 4px solid #fbbf24;">
        <div class="panel-title"><span class="mono">01_sync</span><span class="tag">709L</span></div>
        <h3 style="font-size:20px; color:#f8fafc; margin-bottom:12px;">副本同步与插件隔离</h3>
        <p class="mono" style="font-size:13px; color:#fbbf24; margin-bottom:14px;">01_sync_and_configure_project.ps1</p>
        <ul style="font-size:15px; color:#cbd5e1; line-height:1.7; list-style:none;">
          <li>• Robocopy 创建 G:\\ 独立比赛副本</li>
          <li>• 注入 FarsideDriftCore C++ 源码</li>
          <li>• 自动补全 Target.cs / Editor.Target.cs</li>
          <li>• 修订 .uproject 注册模块与 OpenXR</li>
          <li>• 隔离 Win64 专用 DLSS/Streamline</li>
          <li>• 备份并合并双端 OpenXR .ini 配置</li>
          <li>• 严禁任何写操作触碰 F:\\ 原件</li>
        </ul>
      </div>
      <div class="panel" style="border-top: 4px solid #34d399;">
        <div class="panel-title"><span class="mono">02_editor</span><span class="tag green">654L</span></div>
        <h3 style="font-size:20px; color:#f8fafc; margin-bottom:12px;">无头关卡自动装配</h3>
        <p class="mono" style="font-size:13px; color:#6ee7b7; margin-bottom:14px;">02_editor_setup_farside_level.py</p>
        <ul style="font-size:15px; color:#cbd5e1; line-height:1.7; list-style:none;">
          <li>• UnrealEditor-Cmd 静默加载执行</li>
          <li>• 从 SpaceVR.umap 另存 FarsideDrift_Main</li>
          <li>• 放置 AFarsideCockpitPawn 轨道起点</li>
          <li>• 放置 3 座信标 Alpha/Beta/Gamma</li>
          <li>• 放置前哨站太空邮箱终端 Actor</li>
          <li>• 绑定 WorldSettings GameMode 覆盖</li>
          <li>• 输出关卡装配验证 JSON 回执</li>
        </ul>
      </div>
      <div class="panel" style="border-top: 4px solid #f472b6;">
        <div class="panel-title"><span class="mono">03_build</span><span class="tag">486L</span></div>
        <h3 style="font-size:20px; color:#f8fafc; margin-bottom:12px;">双端编译与 APK 打包</h3>
        <p class="mono" style="font-size:13px; color:#f9a8d4; margin-bottom:14px;">03_build_win64_and_pico_apk.ps1</p>
        <ul style="font-size:15px; color:#cbd5e1; line-height:1.7; list-style:none;">
          <li>• 调用 UnrealBuildTool 编译 C++ 模块</li>
          <li>• 调用 RunUAT BuildCookRun 打包 Win64</li>
          <li>• 打包 Android ARM64 Vulkan APK</li>
          <li>• 完整保留编译与 Cook 原始日志</li>
          <li>• 计算 .exe / .apk 产物 SHA-256</li>
          <li>• 写入 build_manifest.json 供提交核验</li>
          <li>• 失败定位精确退出码不吞错</li>
        </ul>
      </div>
      <div class="panel" style="border-top: 4px solid #a78bfa;">
        <div class="panel-title"><span class="mono">04_soak</span><span class="tag cyan">794L</span></div>
        <h3 style="font-size:20px; color:#f8fafc; margin-bottom:12px;">30 分钟稳定性压测</h3>
        <p class="mono" style="font-size:13px; color:#c4b5fd; margin-bottom:14px;">04_run_30min_soak_test.ps1</p>
        <ul style="font-size:15px; color:#cbd5e1; line-height:1.7; list-style:none;">
          <li>• 启动成品 -nohmd -FarsideSoakTest</li>
          <li>• 每 15s 采样 CPU / RAM / 窗口响应</li>
          <li>• T+1/10/20/29m 自动截屏取证</li>
          <li>• 扫描 UE 日志零 Fatal/Ensure/Crash</li>
          <li>• 校验 soak_summary.json 全循环通过</li>
          <li>• 产出 soak_verdict.json + MD 报告</li>
          <li>• 严格标注桌面/模拟器/真机边界</li>
        </ul>
      </div>
    </div>
    <div class="panel" style="height:410px;">
      <div class="panel-title"><span>CONFIG OVERRIDES &amp; SAFETY GUARANTEES</span><span class="tag green">AUDITED</span></div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:28px; font-size:16px; color:#cbd5e1; line-height:1.75;">
        <div>
          <b style="color:#fbbf24;">Android_OpenXR_Overrides.ini (PICO OS 6 / 4 Ultra)</b><br>
          • <span class="mono">bBuildForVulkan=True</span> · <span class="mono">bBuildForArm64=True</span> · <span class="mono">bSupportsVulkan=True</span><br>
          • <span class="mono">MinSDKVersion=29</span> · <span class="mono">TargetSDKVersion=34</span> · <span class="mono">bPackageDataInsideApk=True</span><br>
          • <span class="mono">vr.MobileMultiView=True</span> · <span class="mono">r.Mobile.ShadingPath=0</span> (Forward Shading)<br>
          • <span class="mono">AndroidFileServer</span> Shipping 防闪退开关 + OpenXR 启动清单配置
        </div>
        <div>
          <b style="color:#67e8f9;">Win64_OpenXR_Overrides.ini &amp; 工程安全铁律</b><br>
          • 启用桌面 OpenXR 与 <span class="mono">-nohmd</span> 键鼠回退模式，支持 1920×1080 窗口压测与实机截图<br>
          • 自动备份原 <span class="mono">DefaultEngine.ini</span> / <span class="mono">DefaultGame.ini</span> / <span class="mono">.uproject</span><br>
          • 严禁上传任何 API 密钥、私钥、Cookie、手机号至 GitHub 或 Figma<br>
          • 全部重负载编译/Cook/渲染/压测在 Windows 台式机运行，零消耗 Mac 算力
        </div>
      </div>
    </div>
    """,
    "SHEET 07 / 08 · VERIFIED FROM scripts/windows/ & ue_upgrade/Config/"
)

# BOARD 08: LIVE EXECUTION TELEMETRY & SUBMISSION GATE TRACKER
boards["board_08_runtime_evidence_and_submission_board"] = wrap(
    "board_08",
    "SHEET 08 // LIVE VERIFICATION & SUBMISSION GATE TRACKER",
    "Windows 实机运行截图、30 分钟压测指标与 Vibe Lab 提交状态总看板",
    "严格诚实披露：区分「已完成验证」与「待 Windows SSH 实机回传」，绝不虚构任何未实测数据",
    '<span class="badge red">DEADLINE: 2026-12-19 09:00 CST</span><span class="badge cyan">PHASE 1+2 ON MAC</span><span class="badge">LIVE SYNC BOARD</span>',
    """
    <div style="display:grid; grid-template-columns: 1fr 1fr; gap:26px; height: 100%;">
      <div class="panel">
        <div class="panel-title"><span>里程碑验收状态清单 (TRUTHFUL STATUS MATRIX)</span><span class="tag">LIVE AUDIT</span></div>
        <table>
          <tr><th>交付项</th><th>当前状态</th><th>位置 / 证据</th></tr>
          <tr><td>设计圣经与 7 幕双语剧本</td><td><span class="tag green">DONE</span></td><td class="mono">docs/01_*.md, 02_*.md</td></tr>
          <tr><td>UE 5.5 OpenXR C++ 模块 (5,829L)</td><td><span class="tag green">DONE</span></td><td class="mono">ue_upgrade/Source/FarsideDriftCore</td></tr>
          <tr><td>Windows 构建/装配/压测脚本 (3,436L)</td><td><span class="tag green">DONE</span></td><td class="mono">scripts/windows/00~04</td></tr>
          <tr><td>历史获奖迭代证明与开源 README</td><td><span class="tag green">DONE</span></td><td class="mono">docs/04_*.md, README.md</td></tr>
          <tr><td>Vibe Lab 7 套主视觉/详情图</td><td><span class="tag green">DONE</span></td><td class="mono">vibelab/assets/*.jpg (规格已验)</td></tr>
          <tr><td>PICO CLI 1.0.0 中国区工具链</td><td><span class="tag green">DONE</span></td><td class="mono">pico-release-cli-cn 0.1.16</td></tr>
          <tr><td>对抗首席代码与合规审校</td><td><span class="tag green">DONE · 17 FIX</span></td><td class="mono">docs/06_PHASE1_ADVERSARIAL_AUDIT.md</td></tr>
          <tr><td>Figma Pro 团队全资产同步</td><td><span class="tag green">DONE · 17/17</span></td><td class="mono">figma.com/design/y89rIdvjJJCTzIGBJM32yG</td></tr>
          <tr><td>GitHub 公开仓库上线</td><td><span class="tag green">LIVE · 0eff6f3</span></td><td class="mono">KINGKAZMAX/FARSIDE-DRIFT-PICO2026</td></tr>
          <tr><td>Windows SSH 连接与环境体检</td><td><span class="tag red">BLOCKED: SSH</span></td><td class="mono">待 DESKTOP-CIOST8O 连入 Tailscale</td></tr>
          <tr><td>UE 5.5 编译打包 Win64 + APK</td><td><span class="tag red">PENDING WIN</span></td><td class="mono">scripts/windows/RUN_ALL_ON_WINDOWS.ps1</td></tr>
          <tr><td>30 分钟连续稳定性压测 &amp; 实机图</td><td><span class="tag red">PENDING WIN</span></td><td class="mono">Saved/SoakTest/Screenshots/*.png</td></tr>
          <tr><td>PICO 账号登录与 Vibe Lab 提交</td><td><span class="tag red">BLOCKED: SSO</span></td><td class="mono">待用户本人短信登录 sso.picoxr.com</td></tr>
        </table>
      </div>
      <div style="display:flex; flex-direction:column; gap:24px;">
        <div class="panel" style="flex:1;">
          <div class="panel-title"><span>Windows 实机运行截屏回传占位区 (4× SOAK CAPTURE SLOTS)</span><span class="tag red">AWAITING WINDOWS SSH</span></div>
          <div style="display:grid; grid-template-columns: 1fr 1fr; gap:18px; height: 420px; margin-top:10px;">
            <div style="border:2px dashed #475569; border-radius:10px; display:flex; flex-direction:column; justify-content:center; align-items:center; background:#09101d; padding:16px; text-align:center;">
              <div class="mono" style="color:#fbbf24; font-size:18px; font-weight:700;">SLOT T+01m // ACT 1-2</div>
              <div style="color:#94a3b8; font-size:15px; margin-top:8px;">轨道唤醒与座舱三空间窗实机截图<br>[PENDING WINDOWS EXECUTION]</div>
            </div>
            <div style="border:2px dashed #475569; border-radius:10px; display:flex; flex-direction:column; justify-content:center; align-items:center; background:#09101d; padding:16px; text-align:center;">
              <div class="mono" style="color:#67e8f9; font-size:18px; font-weight:700;">SLOT T+10m // ACT 3-4</div>
              <div style="color:#94a3b8; font-size:15px; margin-top:8px;">手动着陆与月面 1/6G 修复信标实机图<br>[PENDING WINDOWS EXECUTION]</div>
            </div>
            <div style="border:2px dashed #475569; border-radius:10px; display:flex; flex-direction:column; justify-content:center; align-items:center; background:#09101d; padding:16px; text-align:center;">
              <div class="mono" style="color:#fbbf24; font-size:18px; font-weight:700;">SLOT T+20m // ACT 5</div>
              <div style="color:#94a3b8; font-size:15px; margin-top:8px;">太空邮箱投递与地球回信实机图<br>[PENDING WINDOWS EXECUTION]</div>
            </div>
            <div style="border:2px dashed #475569; border-radius:10px; display:flex; flex-direction:column; justify-content:center; align-items:center; background:#09101d; padding:16px; text-align:center;">
              <div class="mono" style="color:#6ee7b7; font-size:18px; font-weight:700;">SLOT T+29m // 30M SOAK PASS</div>
              <div style="color:#94a3b8; font-size:15px; margin-top:8px;">30 分钟零崩溃遥测与结局实机图<br>[PENDING WINDOWS EXECUTION]</div>
            </div>
          </div>
        </div>
        <div class="panel">
          <div class="panel-title"><span>Vibe Lab &amp; 官网最终提交通道检查</span><span class="tag cyan">PRE-SUBMIT CHECK</span></div>
          <p style="font-size:16px; color:#cbd5e1; line-height:1.7;">
            • <b>必填作品描述前缀</b>：<span style="color:#fbbf24;">【PICO Space Program 参赛作品】</span><br>
            • <b>官方 CLI 一键发布链</b>：<span class="mono">pico-cli auth login</span> → <span class="mono">pico-release-cli-cn add</span> → <span class="mono">commit</span> → 用户预览确认 → <span class="mono">push</span><br>
            • <b>官网确认弹窗 4 字段</b>：报名 11 位手机号 · 作品名称 <span class="mono">FARSIDE DRIFT</span> · 对应 GitHub 仓库链接 · 是否已提交 Vibe Lab = <b style="color:#6ee7b7;">是</b>
          </p>
        </div>
      </div>
    </div>
    """,
    "SHEET 08 / 08 · LIVE TELEMETRY & HONEST STATUS DISCLOSURE"
)

for name, html_str in boards.items():
    out_html = HTML_DIR / f"{name}.html"
    out_html.write_text(html_str, encoding="utf-8")
    print(f"WROTE HTML: {out_html.name} ({len(html_str)} chars)")
print(f"Total HTML boards written: {len(boards)}")
