import fs from "fs";
import path from "path";

const OUT_DIR = "/Users/mekzenx2/Documents/ChatGPT/PICO比赛/assets_nano3_nasa_spacex";
fs.mkdirSync(OUT_DIR, { recursive: true });

const JOBS = [
  {
    id: "ns_01_lunar_farside_lro_bg",
    category: "NASA LRO Background",
    title: "NASA LRO / ARTEMIS — LUNAR FARSIDE SOUTH POLE-AITKEN BASIN",
    prompt:
      "16:9 widescreen ultra-photorealistic authentic space photography strictly referencing official NASA Artemis Orion and Lunar Reconnaissance Orbiter (LRO) press imagery: wide low-altitude orbital panorama over the lunar farside South Pole-Aitken Basin. Razor-sharp silver-grey cratered anorthosite lunar horizon illuminated by harsh 10-degree low-angle sunlight casting pitch-black zero-atmosphere shadows inside deep craters, stark ink-black starless vacuum sky due to true camera daylight exposure, crisp distant sunlit crater peaks, subtle crescent blue-and-white Earth just emerging above the far lunar limb at realistic angular scale. Zero sci-fi neon, zero atmospheric haze, zero lens flares, zero text, authentic NASA 70mm Hasselblad / Orion optical realism."
  },
  {
    id: "ns_02_starship_hls_touchdown",
    category: "SpaceX HLS Descent",
    title: "SPACEX STARSHIP HLS INSPIRED — FARSIDE RETRO-BURN TOUCHDOWN",
    prompt:
      "16:9 widescreen ultra-photorealistic aerospace photography strictly referencing official SpaceX Starship HLS lunar lander press renders and NASA Artemis official mission visuals: sleek matte-white and brushed 304L stainless-steel cylindrical lunar lander descending cleanly toward the dark jagged lunar farside crater floor. Subtle high-mounted mid-body ring landing thrusters firing tight clean supersonic vacuum plumes while minimal fine grey lunar regolith dust skims radially across the crater floor under harsh razor-sharp low-angle sunlight, pitch-black starless lunar sky, crisp stark spacecraft shadow projected onto the cratered terrain. Pure SpaceX / NASA industrial aerospace realism, zero sci-fi neon glow, zero text, zero watermarks."
  },
  {
    id: "ns_03_dragon_cockpit_blackout",
    category: "SpaceX Dragon Cockpit",
    title: "SPACEX CREW DRAGON INSPIRED — MINIMALIST FARSIDE ORBITAL COCKPIT",
    prompt:
      "16:9 widescreen ultra-photorealistic first-person VR cockpit interior strictly referencing official SpaceX Crew Dragon flight deck photographs and SpaceX Starship telemetry UI: ultra-clean matte-white and charcoal carbon-fiber minimalist spacecraft interior with precision anodized seams. Center-mounted sleek dark glass flight displays showing razor-sharp SpaceX-style minimalist white, ice-blue, and muted amber vector orbital telemetry arcs, delta-V bar, and LOS FARSIDE COMMS BLACKOUT indicator, paired with tactile brushed-aluminum manual abort and retro-burn thrust levers below. Through the clean beveled quartz window, blinding sunlit lunar farside craters contrast starkly against absolute vacuum blackness. Pure authentic SpaceX aerospace photography, zero cluttered sci-fi neon, zero watermarks."
  },
  {
    id: "ns_04_polaris_eva_suit_turnaround",
    category: "SpaceX/NASA EVA Suit",
    title: "SPACEX POLARIS DAWN & NASA xEMU — LUNAR EVA SUIT REFERENCE",
    prompt:
      "16:9 widescreen aerospace engineering turnaround reference sheet on a clean neutral dark slate studio background, showing three crisp uncropped views side-by-side (01. FRONT VIEW, 02. SIDE VIEW, 03. BACK VIEW) strictly referencing official SpaceX Polaris Dawn EVA spacesuit and NASA Artemis xEMU official photography. Matte crisp white technical orthofabric suit with sleek dark charcoal articulated accordion shoulder, elbow, and knee mobility joints, streamlined white-and-black composite helmet featuring a dark copper-gold reflective curved polycarbonate visor, compact clean white PLSS thermal backpack with anodized titanium quick-disconnect ports, subtle minimalist mission stripes and fine lunar grey dust on the boots. Authentic SpaceX and NASA industrial design realism, clean studio lighting, no watermarks."
  },
  {
    id: "ns_05_starlink_jpl_relay_beacon",
    category: "NASA JPL + SpaceX Hardware",
    title: "NASA JPL / SPACEX STARLINK INSPIRED — LUNAR RELAY BEACON",
    prompt:
      "16:9 widescreen ultra-photorealistic lunar surface hardware photography strictly referencing official NASA JPL CLPS lunar landers and SpaceX Starlink flat phased-array industrial engineering: compact matte-white ceramic and brushed titanium tripod lunar relay transceiver anchored on grey powdery lunar farside regolith. Features a clean articulating flat white phased-array and fine wire-mesh S-band antenna panel, crinkled gold Kapton MLI thermal foil neatly taped around the lower avionics core, precision anodized tripod legs with circular lunar footpads, and a minimalist tactile EVA crank handle with a crisp three-segment status bar. Harsh low-angle lunar sunlight, stark razor-sharp pitch-black shadow across the dusty crater rim, true NASA Apollo surface photography look, zero text, zero watermarks."
  },
  {
    id: "ns_06_space_mailbox_artemis_outpost",
    category: "NASA/SpaceX Outpost",
    title: "ARTEMIS / SPACEX INSPIRED — LUNAR FARSIDE SPACE MAILBOX OUTPOST",
    prompt:
      "16:9 widescreen ultra-photorealistic lunar surface scene strictly referencing official NASA Artemis Base Camp concepts and SpaceX industrial hardware aesthetics: a lone astronaut in a sleek matte-white SpaceX/NASA EVA spacesuit with dark articulated joints and gold reflective visor standing beside an authentic aerospace lunar communication terminal monolith (Space Mailbox) on a sunlit farside basalt ridge. The terminal is built of matte-white thermal-coated aluminum, brushed titanium panels, gold Kapton thermal foil at the base, a sleek dark high-contrast SpaceX-style glass screen showing a minimalist T+1.28s white-and-amber Earth-Moon waveform trace, and a single machined green-anodized mechanical transmit pull lever. Harsh pure white sunlight, pitch-black starless sky, deep dramatic lunar shadows, zero fake fog, zero watermarks."
  },
  {
    id: "ns_07_orion_earthrise_orbit_bg",
    category: "NASA Orion Skybox",
    title: "NASA ARTEMIS ORION OFFICIAL STYLE — FARSIDE TERMINATOR & EARTHRISE SKYBOX",
    prompt:
      "16:9 widescreen ultra-photorealistic space panorama strictly referencing the iconic official NASA Artemis I Orion Earthrise photograph and SpaceX orbital camera live views: wide unobstructed view across the sunlit grey pockmarked lunar farside curve transitioning sharply into the pitch-black nightside terminator. Suspended cleanly in the absolute black vacuum above the distant cratered lunar limb hangs a razor-sharp sunlit crescent blue-and-white Earth with realistic swirling cloud bands and wafer-thin blue atmospheric limb. Zero spacecraft clutter, zero sci-fi glow, authentic NASA optical camera sensor dynamic range, ideal as a VR skybox and competition key background, zero text, zero watermarks."
  },
  {
    id: "ns_08_hls_lander_base_panorama",
    category: "NASA Artemis Surface",
    title: "ARTEMIS III / SPACEX HLS — LUNAR FARSIDE LANDING ZONE PANORAMA",
    prompt:
      "16:9 widescreen ultra-photorealistic wide lunar surface establishing photograph strictly referencing official NASA Artemis III landing site renders and SpaceX Starship HLS lunar surface artwork: tall gleaming white-and-stainless SpaceX HLS-inspired lunar lander standing majestically on a flat sunlit patch inside a dramatic dark South Pole-Aitken lunar crater, with a sleek EVA elevator platform lowered near the dusty lunar regolith. Two distant white-and-gold lunar relay beacons glint sharply on elevated crater ridges in the background, stark black vacuum sky overhead, crisp bootprints and rover tracks in the fine grey lunar dust, authentic NASA surface documentary photography lighting, zero text, zero watermarks."
  },
  {
    id: "ns_09_spacex_hud_telemetry_plate",
    category: "SpaceX UI Benchmark",
    title: "SPACEX FLIGHT TELEMETRY INSPIRED — PICO OPENXR SPATIAL HUD DESIGN",
    prompt:
      "16:9 widescreen crisp clean aerospace UI & VR HUD design showcase strictly referencing official SpaceX Dragon touchscreen telemetry and SpaceX Starship launch broadcast graphic minimalism, projected cleanly inside a dark lunar farside VR viewport. Floating curved ultra-thin monochrome-white, ice-cyan, and muted-amber vector glass telemetry overlays showing: left thin orbital trajectory ellipse around the Moon with real-time altitude 14.2 KM and velocity 1,620 M/S; center minimalist pitch-ladder horizon over the real sunlit lunar farside crater horizon; right clean signal latency graph reading T+1.28s EARTH LINK and 3 relay node lock icons. Razor-sharp SpaceX Swiss-style aerospace typography and hairline grids, zero cyberpunk clutter, no watermarks."
  },
  {
    id: "ns_10_ending_ascent_starship_plume",
    category: "SpaceX Orbital Ascent",
    title: "SPACEX / NASA ORBITAL RETURN — LUNAR FARSIDE ASCENT LIFTOFF",
    prompt:
      "16:9 widescreen ultra-photorealistic aerospace launch photography strictly referencing official SpaceX Raptor vacuum burn footage and NASA Apollo/Artemis ascent imagery: sleek matte-white and brushed stainless-steel lunar ascent spacecraft lifting cleanly off the sunlit cratered lunar farside surface into absolute pitch-black space, driven by a realistic faint translucent pale-blue-and-white vacuum exhaust plume expanding smoothly in zero atmosphere. Below, the dark crater basin and tiny glowing lunar communication outpost recede while a crisp blue-and-white crescent Earth appears past the sunlit lunar horizon. Authentic NASA/SpaceX documentary camera realism, zero Hollywood fireballs, zero text, zero watermarks."
  }
];

const WORKER_COUNT = 3;

async function generateOneOnPage(page, job, workerId) {
  const outPath = path.join(OUT_DIR, `${job.id}.png`);
  if (fs.existsSync(outPath) && fs.statSync(outPath).size > 100000) {
    console.log(`[NS-W${workerId}] SKIP (exists): ${job.id}`);
    return { id: job.id, category: job.category, title: job.title, status: "skipped", path: outPath, bytes: fs.statSync(outPath).size };
  }

  const t0 = Date.now();
  for (let attempt = 1; attempt <= 2; attempt++) {
    try {
      console.log(`[NS-W${workerId}] START (attempt ${attempt}): ${job.id}`);
      await page.goto("https://gemini.google.com/image", { waitUntil: "domcontentloaded" });
      await new Promise((r) => setTimeout(r, 3500));

      let boxReady = false;
      for (let w = 0; w < 15; w++) {
        boxReady = await page.evaluate(() => {
          const el = document.querySelector('div[role="textbox"][aria-label="Enter a prompt for Gemini"]');
          return !!(el && el.getBoundingClientRect().width > 0);
        });
        if (boxReady) break;
        await new Promise((r) => setTimeout(r, 1000));
      }
      if (!boxReady) throw new Error("Prompt textbox not ready on /image");

      const baselineSrcs = await page.evaluate(() =>
        [...document.querySelectorAll("img")]
          .filter((im) => im.complete && im.naturalWidth >= 512)
          .map((im) => im.src)
      );

      const inserted = await page.evaluate((text) => {
        const el = document.querySelector('div[role="textbox"][aria-label="Enter a prompt for Gemini"]');
        if (!el) return false;
        el.focus();
        document.execCommand("selectAll", false, null);
        document.execCommand("insertText", false, text);
        return true;
      }, job.prompt);
      if (!inserted) throw new Error("Failed to insert prompt text");
      await new Promise((r) => setTimeout(r, 700));

      const sent = await page.evaluate(() => {
        const btn = [...document.querySelectorAll("button")].find((b) => {
          const r = b.getBoundingClientRect();
          const aria = (b.getAttribute("aria-label") || "").toLowerCase();
          return r.width > 0 && (aria.includes("send") || aria.includes("submit") || aria.includes("发送"));
        });
        if (btn) {
          btn.click();
          return true;
        }
        return false;
      });
      if (!sent) await page.keyboard.press("Enter");

      let found = null;
      for (let i = 0; i < 55; i++) {
        await new Promise((r) => setTimeout(r, 2000));
        found = await page.evaluate((oldSrcs) => {
          const imgs = [...document.querySelectorAll("img")].filter(
            (im) =>
              im.complete &&
              im.naturalWidth >= 512 &&
              !oldSrcs.includes(im.src) &&
              (im.src.startsWith("blob:") || im.src.includes("googleusercontent.com") || im.src.startsWith("data:")) &&
              !im.src.includes("=s64") &&
              !im.src.includes("=s32")
          );
          if (imgs.length === 0) {
            const bodyTxt = (document.body.innerText || "").slice(-500);
            const rateLimited = /limit|quota|too many|try again later|reached your/i.test(bodyTxt);
            return { ready: false, rateLimited, tail: bodyTxt.slice(-180) };
          }
          const im = imgs[imgs.length - 1];
          try {
            const c = document.createElement("canvas");
            c.width = im.naturalWidth;
            c.height = im.naturalHeight;
            const ctx = c.getContext("2d");
            ctx.drawImage(im, 0, 0);
            const dataUrl = c.toDataURL("image/png");
            return { ready: true, w: im.naturalWidth, h: im.naturalHeight, dataUrl };
          } catch (e) {
            return { ready: false, drawErr: String(e) };
          }
        }, baselineSrcs);

        if (found && found.ready && found.dataUrl) break;
        if (found && found.rateLimited && i > 8) {
          throw new Error("Possible rate-limit notice: " + found.tail);
        }
      }

      if (!found || !found.ready || !found.dataUrl) {
        throw new Error(`Timed out waiting for image (${JSON.stringify(found)})`);
      }

      const b64 = found.dataUrl.split(",")[1];
      const buf = Buffer.from(b64, "base64");
      const tmpPath = outPath + ".tmp";
      fs.writeFileSync(tmpPath, buf);
      fs.renameSync(tmpPath, outPath);
      const sec = ((Date.now() - t0) / 1000).toFixed(1);
      console.log(`[NS-W${workerId}] DONE: ${job.id} (${found.w}x${found.h}, ${buf.length} bytes, ${sec}s)`);
      return {
        id: job.id,
        category: job.category,
        title: job.title,
        status: "ok",
        path: outPath,
        width: found.w,
        height: found.h,
        bytes: buf.length,
        elapsedSec: Number(sec)
      };
    } catch (err) {
      console.log(`[NS-W${workerId}] WARN (${job.id} attempt ${attempt}): ${err.message}`);
      await new Promise((r) => setTimeout(r, 3000));
    }
  }
  return { id: job.id, category: job.category, title: job.title, status: "failed" };
}

const task = await useTaskSpace("pico-farside-drift");
const tabs = await task.tabs();
let p4 = tabs.find((t) => t.label === "p4") ? task.page("p4") : await task.newPage();
const extraPages = [];
const workerPages = [p4];
for (let i = 1; i < WORKER_COUNT; i++) {
  const np = await task.newPage();
  extraPages.push(np);
  workerPages.push(np);
}

const queue = [...JOBS];
const results = [];

await Promise.all(
  workerPages.map(async (page, idx) => {
    while (queue.length > 0) {
      const job = queue.shift();
      if (!job) break;
      const res = await generateOneOnPage(page, job, idx + 1);
      results.push(res);
    }
  })
);

for (const ep of extraPages) {
  try {
    await ep.close();
  } catch (e) {}
}

const manifestPath = path.join(OUT_DIR, "manifest.json");
const summary = {
  generatedAt: new Date().toISOString(),
  model: "Google Gemini Web — Nano Banana 3 (NASA Artemis / LRO & SpaceX Starship HLS / Dragon / Polaris Official Photo Benchmark)",
  totalRequested: JOBS.length,
  okCount: results.filter((r) => r.status === "ok" || r.status === "skipped").length,
  failedCount: results.filter((r) => r.status === "failed").length,
  items: results
};
fs.writeFileSync(manifestPath, JSON.stringify(summary, null, 2));
console.log("NASA_SPACEX_BATCH_SUMMARY:", JSON.stringify({ okCount: summary.okCount, failedCount: summary.failedCount, manifestPath }));
