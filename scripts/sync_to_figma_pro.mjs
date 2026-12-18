// Incremental, Idempotent Figma Pro Team Auto-Sync for PICO Space Program 2026: FARSIDE DRIFT
// Target File: https://www.figma.com/design/y89rIdvjJJCTzIGBJM32yG/ (作品集 Pro plan / 01 工作项目)
// Usage: ego-browser nodejs < /Users/mekzenx2/Documents/ChatGPT/PICO比赛/scripts/sync_to_figma_pro.mjs

const fs = await import("node:fs/promises");
const path = await import("node:path");

const ROOT = "/Users/mekzenx2/Documents/ChatGPT/PICO比赛";
const FILE_KEY = "y89rIdvjJJCTzIGBJM32yG";
const STATE_PATH = `${ROOT}/figma_boards/figma_synced_state.json`;
const PAGE_IDS_PATH = `${ROOT}/figma_boards/figma_page_ids.json`;
const LOG_PATH = `${ROOT}/figma_boards/figma_sync.log`;

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

async function log(msg) {
  const line = `${new Date().toISOString().slice(11, 19)} ${msg}`;
  console.log(line);
  await fs.appendFile(LOG_PATH, line + "\n");
}

await fs.appendFile(LOG_PATH, `\n=== FIGMA PRO SYNC START ${new Date().toISOString()} ===\n`);

let synced = {};
try { synced = JSON.parse(await fs.readFile(STATE_PATH, "utf8")); } catch {}

let pageIds = {};
try { pageIds = JSON.parse(await fs.readFile(PAGE_IDS_PATH, "utf8")); } catch {}

// Discover any real Windows runtime screenshots dynamically when present
const winShotsDir = `${ROOT}/windows_evidence/screenshots`;
let winShotItems = [];
try {
  const files = (await fs.readdir(winShotsDir)).filter((f) => /\.(png|jpe?g)$/i.test(f)).sort();
  for (const f of files) {
    const id = `win_${f.replace(/\.[^.]+$/, "")}`;
    winShotItems.push({ id, name: `${id}｜Windows实机截图`, file: `${winShotsDir}/${f}` });
  }
} catch {}

// Helper: dynamically discover asset directories (Nano Banana 3 batches & Wave 2 captures)
async function discoverDirItems(dirPath, prefix, suffixLabel) {
  const out = [];
  try {
    const files = (await fs.readdir(dirPath)).filter((f) => /\.(png|jpe?g)$/i.test(f)).sort();
    for (const f of files) {
      const base = f.replace(/\.[^.]+$/, "");
      const id = `${prefix}_${base}`;
      out.push({ id, name: `${id}｜${suffixLabel}`, file: `${dirPath}/${f}` });
    }
  } catch {}
  return out;
}

const nano3Items = await discoverDirItems(`${ROOT}/assets_nano3`, "nb3", "NanoBanana3概念与三视图");
const nasaSpaceXItems = await discoverDirItems(`${ROOT}/assets_nano3_nasa_spacex`, "nsx", "NASA_SpaceX官方基准");
const wave2CaptureItems = await discoverDirItems(`${ROOT}/figma_boards/wave2_captures`, "w2c", "Wave2路演Demo与验收实拍");

const PAGES = [
  {
    key: "p01_visuals",
    title: "01｜核心视觉与 Vibe Lab 规范资产",
    cols: 3, cw: 2900, rh: 1800,
    items: [
      { id: "vl_icon", name: "vl_icon｜VibeLab应用图标_1024x1024", file: `${ROOT}/vibelab/assets/icon_1024x1024.jpg` },
      { id: "vl_poster_wide", name: "vl_poster_wide｜宽幅宣传海报_2560x1440", file: `${ROOT}/vibelab/assets/poster_wide_2560x1440.jpg` },
      { id: "vl_poster_sq", name: "vl_poster_sq｜方形宣传海报_1024x1024", file: `${ROOT}/vibelab/assets/poster_square_1024x1024.jpg` },
      { id: "vl_det01_eva", name: "vl_det01_eva｜第4幕月面低重力出舱与信标校准", file: `${ROOT}/vibelab/assets/detail_01_lunar_eva_2560x1440.jpg` },
      { id: "vl_det02_mail", name: "vl_det02_mail｜第5幕太空邮箱空间交互终端", file: `${ROOT}/vibelab/assets/detail_02_space_mailbox_2560x1440.jpg` },
      { id: "vl_det03_cockpit", name: "vl_det03_cockpit｜第2幕座舱三空间窗与月背失联", file: `${ROOT}/vibelab/assets/detail_03_cockpit_blackout_2560x1440.jpg` },
      { id: "vl_det04_return", name: "vl_det04_return｜第6幕地球回信与返航点火升空", file: `${ROOT}/vibelab/assets/detail_04_return_burn_2560x1440.jpg` },
    ],
  },
  {
    key: "p02_floorplan",
    title: "02｜关卡平面图与空间 UI 蓝图",
    cols: 2, cw: 2900, rh: 1800,
    items: [
      { id: "b01_floorplan", name: "b01_floorplan｜月球背面基地总平面图与7幕空间动线", file: `${ROOT}/figma_boards/png/board_01_lunar_level_floorplan.png` },
      { id: "b02_spatial_hud", name: "b02_spatial_hud｜座舱三窗口空间UI与OpenXR防晕蓝图", file: `${ROOT}/figma_boards/png/board_02_spatial_cockpit_hud_blueprint.png` },
    ],
  },
  {
    key: "p03_process",
    title: "03｜7幕玩法与多Agent研发过程图",
    cols: 2, cw: 2900, rh: 1800,
    items: [
      { id: "b03_seven_act", name: "b03_seven_act｜7幕玩法过程图与太空邮箱三结局状态机", file: `${ROOT}/figma_boards/png/board_03_seven_act_gameplay_flow.png` },
      { id: "b04_pipeline", name: "b04_pipeline｜多Agent研发对抗审校与压测交付过程图", file: `${ROOT}/figma_boards/png/board_04_multi_agent_pipeline.png` },
    ],
  },
  {
    key: "p04_iteration",
    title: "04｜迭代对比与原作参考（v1.0→v2.0）",
    cols: 3, cw: 2900, rh: 1800,
    items: [
      { id: "b05_iteration", name: "b05_iteration｜望宇逐月v1.0到FARSIDE_DRIFT_v2.0迭代矩阵", file: `${ROOT}/figma_boards/png/board_05_iteration_v1_to_v2_matrix.png` },
      { id: "ref01_orbital", name: "ref01_orbital｜原作美学参考_轨道空间站VHS遥测感", file: `${ROOT}/figma_boards/refs/ref_01_orbital_station_vhs.jpg` },
      { id: "ref02_outpost", name: "ref02_outpost｜原作美学参考_月面基地与垂直着陆器", file: `${ROOT}/figma_boards/refs/ref_02_lunar_outpost_concept.jpg` },
    ],
  },
  {
    key: "p05_code",
    title: "05｜UE 5.5 + OpenXR C++ 与脚本代码架构图",
    cols: 2, cw: 2900, rh: 1800,
    items: [
      { id: "b06_cpp_arch", name: "b06_cpp_arch｜FarsideDriftCore_UE5.5_OpenXR_C++类图", file: `${ROOT}/figma_boards/png/board_06_ue55_cpp_code_architecture.png` },
      { id: "b07_win_code", name: "b07_win_code｜Windows自动化构建关卡装配与30分钟压测架构", file: `${ROOT}/figma_boards/png/board_07_windows_automation_and_soak_code.png` },
    ],
  },
  {
    key: "p06_runtime",
    title: "06｜Windows 实机截图与 30 分钟压测看板",
    cols: 3, cw: 2900, rh: 1800,
    items: [
      { id: "b08_status", name: "b08_status｜实机验真进度与VibeLab提交总看板", file: `${ROOT}/figma_boards/png/board_08_runtime_evidence_and_submission_board.png` },
      { id: "b08_status_v2", name: "b08_status_v2｜审校17项全修与GitHub上线实时看板", file: `${ROOT}/figma_boards/png/board_08_runtime_evidence_and_submission_board_v2.png` },
      ...winShotItems,
    ],
  },
  {
    key: "p07_nano3_props_acts",
    title: "07｜Nano Banana 3 核心道具三视图与 7 幕结局概念集",
    cols: 5, cw: 1520, rh: 960,
    items: nano3Items,
  },
  {
    key: "p08_nasa_spacex",
    title: "08｜NASA Artemis & SpaceX 官方影像视觉基准资产集",
    cols: 5, cw: 1520, rh: 960,
    items: nasaSpaceXItems,
  },
  {
    key: "p09_wave2_pitch_demo",
    title: "09｜Wave 2 路演 10 页 PPT、3D Demo 与静态验收证据",
    cols: 5, cw: 2800, rh: 1700,
    items: wave2CaptureItems,
  },
];

// Connect to existing TaskSpace "pico-farside-drift"
const spaces = await listTaskSpaces();
const found = spaces.find((s) => s.name === "pico-farside-drift");
const task = !found
  ? await createTaskSpace("pico-farside-drift")
  : found.ownership === "user"
    ? await claimTaskSpace("pico-farside-drift")
    : found.ownership === "agentDelegatedToUser"
      ? await takeOverTaskSpace("pico-farside-drift")
      : await useTaskSpace("pico-farside-drift");

let fp = null;
for (const info of await task.tabs()) {
  if ((info.url || "").includes(FILE_KEY)) {
    fp = task.page(info.label);
    break;
  }
}
if (!fp) {
  fp = task.page("p1");
  await fp.goto(`https://www.figma.com/design/${FILE_KEY}`);
}
await fp.waitForFunction(() => !!document.querySelector('button[data-testid="new-page-button"]'), undefined, { timeout: 45000 });
await sleep(1500);
await fp.keyboard.press("Escape").catch(() => {});

async function setCoord(lbl, val) {
  const rect = await fp.evaluate((l) => {
    const inp = document.querySelector(`[data-testid="properties-panel"] input[aria-label="${l}"]`)
      || document.querySelector(`input[aria-label="${l}"]`);
    return inp ? inp.getBoundingClientRect().toJSON() : null;
  }, lbl);
  if (!rect) throw new Error(`Missing Figma coord input: ${lbl}`);
  await fp.mouse.click(rect.x + rect.width / 2, rect.y + rect.height / 2, { label: `set ${lbl}` });
  await sleep(120);
  await fp.keyboard.press("Meta+a");
  await fp.keyboard.insertText(String(val));
  await fp.keyboard.press("Enter");
  await sleep(160);
}

async function ensurePage(pageKey, title) {
  let nodeId = pageIds[pageKey];
  if (nodeId) {
    const cur = await fp.url();
    if (!cur.includes(`node-id=${nodeId}`)) {
      await fp.goto(`https://www.figma.com/design/${FILE_KEY}?node-id=${nodeId}`);
      await fp.waitForFunction(() => !!document.querySelector('button[data-testid="new-page-button"]'), undefined, { timeout: 45000 });
      await sleep(2500);
    }
    await log(`Opened existing page ${pageKey} (node-id=${nodeId}): ${title}`);
  } else {
    const btnRect = await fp.evaluate(() => {
      const b = document.querySelector('button[data-testid="new-page-button"]');
      return b ? b.getBoundingClientRect().toJSON() : null;
    });
    if (!btnRect) throw new Error("new-page-button not found");
    await fp.mouse.click(btnRect.x + btnRect.width / 2, btnRect.y + btnRect.height / 2, { label: `create page ${pageKey}` });
    await sleep(900);
    await fp.keyboard.press("Meta+a");
    await fp.keyboard.insertText(title);
    await fp.keyboard.press("Enter");
    await sleep(1400);
    const newUrl = await fp.url();
    const m = newUrl.match(/node-id=([^&]+)/);
    if (m) {
      pageIds[pageKey] = m[1];
      await fs.writeFile(PAGE_IDS_PATH, JSON.stringify(pageIds, null, 2));
    }
    await log(`Created page ${pageKey} (node-id=${m?.[1]}): ${title}`);
  }
  await fp.mouse.click(760, 460, { label: "focus figma canvas" });
  await fp.keyboard.press("Escape");
  await sleep(200);
  await fp.keyboard.press("Shift+0");
  await sleep(300);
}

let placedCount = 0;
for (const pg of PAGES) {
  if (!synced[pg.key]) synced[pg.key] = [];
  const pending = [];
  for (const item of pg.items) {
    const st = await fs.stat(item.file).catch(() => null);
    if (!st || st.size < 1000) {
      await log(`[SKIP] Missing/empty file: ${item.file}`);
      continue;
    }
    if (!synced[pg.key].includes(item.id)) pending.push(item);
  }
  if (pending.length === 0) {
    await log(`[UP-TO-DATE] ${pg.title} (${synced[pg.key].length} synced)`);
    continue;
  }
  await ensurePage(pg.key, pg.title);
  for (const item of pending) {
    const idx = synced[pg.key].length;
    const col = idx % pg.cols;
    const row = Math.floor(idx / pg.cols);
    const x = 1000 + col * pg.cw;
    const y = 1000 + row * pg.rh;

    await fp.mouse.click(760, 460, { label: "clear canvas selection" });
    await sleep(120);
    await fp.keyboard.press("Escape");
    await sleep(150);

    const fcPromise = fp.waitForFileChooser({ timeout: 15000 });
    await fp.keyboard.press("Meta+Shift+k");
    const fc = await fcPromise;
    await fc.setFiles([item.file]);
    await sleep(2200);
    await fp.mouse.click(760, 460, { label: `place ${item.id}` });

    let hasX = false;
    for (let t = 0; t < 16; t++) {
      await sleep(450);
      hasX = await fp.evaluate(() => !!(
        document.querySelector('[data-testid="properties-panel"] input[aria-label="X-position"]')
        || document.querySelector('input[aria-label="X-position"]')
      ));
      if (hasX) break;
      if (t === 4 || t === 10) await fp.mouse.click(760, 460, { label: `retry place ${item.id}` });
    }
    if (!hasX) {
      await log(`[WARN] Retry Meta+Shift+k for ${item.id}`);
      await fp.keyboard.press("Escape");
      await sleep(300);
      const fc2 = fp.waitForFileChooser({ timeout: 15000 });
      await fp.keyboard.press("Meta+Shift+k");
      await (await fc2).setFiles([item.file]);
      await sleep(2800);
      await fp.mouse.click(760, 460, { label: `retry place click ${item.id}` });
      await sleep(1500);
    }

    await setCoord("X-position", x);
    await setCoord("Y-position", y);
    await fp.keyboard.press("Meta+r");
    await sleep(180);
    await fp.keyboard.insertText(item.name);
    await fp.keyboard.press("Enter");
    await sleep(450);

    const confirmed = await fp.evaluate((id) => {
      return [...document.querySelectorAll('[data-testid="layer-row"], [class*="object_row"]')]
        .some((el) => (el.innerText || "").includes(id));
    }, item.id);
    if (!confirmed) {
      await log(`[WARN] Layer ${item.id} not yet seen in layer tree, waiting 2s...`);
      await sleep(2000);
    }
    await fp.keyboard.press("Escape");
    synced[pg.key].push(item.id);
    placedCount++;
    await fs.writeFile(STATE_PATH, JSON.stringify(synced, null, 2));
    await log(`  [OK ${pg.key} #${idx + 1}] (${x}, ${y}) -> ${item.name}`);
  }
  await fp.mouse.click(760, 460, { label: "fit page view" });
  await fp.keyboard.press("Escape");
  await sleep(300);
  await fp.keyboard.press("Shift+1");
  await sleep(2800);
  await fp.screenshot({ path: `${ROOT}/figma_boards/previews/${pg.key}.png` }).then(
    () => log(`  [PREVIEW] Saved figma_boards/previews/${pg.key}.png`),
    (err) => log(`  [WARN] Preview screenshot failed for ${pg.key}: ${err.message}`)
  );
}

await log(`=== FIGMA PRO SYNC COMPLETE: placed=${placedCount} total_synced=${Object.values(synced).flat().length} ===`);
