import fs from "fs";
import path from "path";

const OUT_DIR = "/Users/mekzenx2/Documents/ChatGPT/PICO比赛/assets_nano3_nasa_spacex";
fs.mkdirSync(OUT_DIR, { recursive: true });

const JOBS = [
  {
    id: "ns2_01_lunar_skybox_equirect_horizon",
    category: "NASA LRO Skybox",
    title: "NASA LRO — 180° LUNAR FARSIDE HORIZON SKYBOX BACKDROP",
    prompt:
      "16:9 widescreen ultra-photorealistic uninterrupted lunar landscape panorama strictly referencing official NASA Lunar Reconnaissance Orbiter (LRO) and Apollo 17 Hasselblad wide-angle photography: vast ancient cratered silver-grey lunar farside highland horizon stretching straight across the lower third, illuminated by razor-sharp 10-degree grazing sunlight with ink-black crisp crater shadows, above an absolute pure pitch-black starless daytime vacuum sky filling the upper two-thirds. Zero spacecraft, zero astronauts, zero logos, zero atmospheric haze, zero lens flare, pure optical documentary realism suitable as a VR background reference."
  },
  {
    id: "ns2_02_artemis_gateway_orbital_station",
    category: "NASA Gateway / SpaceX Orbit",
    title: "ACT 01 — LUNAR ORBITAL GATEWAY & TRANSLUNAR FLYBY",
    prompt:
      "16:9 widescreen ultra-photorealistic orbital aerospace photography strictly referencing official NASA Lunar Gateway and SpaceX Dragon XL official renders: sleek matte-white cylindrical orbital habitat modules with large unfolded deep-blue photovoltaic solar arrays and brushed titanium docking rings gliding silently in low lunar orbit above the blinding sunlit pockmarked grey lunar farside curvature against absolute pitch-black deep space. Crisp hard vacuum lighting, realistic micro-foil thermal blankets, zero third-party logos, zero text, zero watermarks."
  },
  {
    id: "ns2_03_hls_airlock_elevator_eva_egress",
    category: "SpaceX HLS EVA Egress",
    title: "ACT 04 — STARSHIP HLS ELEVATOR WINCH LUNAR SURFACE EGRESS",
    prompt:
      "16:9 widescreen ultra-photorealistic documentary space photograph strictly referencing official SpaceX Starship HLS astronaut elevator press renders and NASA Artemis III surface concepts: two crisp minimalist white-and-carbon elevator guide rails descending along the tall gleaming matte-white and brushed stainless-steel hull of a lunar lander, with a lone astronaut in a clean matte-white articulated EVA suit and dark gold-copper reflective visor stepping off the lowered open elevator platform onto powdery grey lunar regolith. Stark razor-sharp 12-degree solar shadow across the crater floor, pitch-black starless sky, zero logos, zero text, zero watermarks."
  },
  {
    id: "ns2_04_lunar_regolith_closeup_boots_rover",
    category: "NASA Macro Surface",
    title: "NASA APOLLO/ARTEMIS — LUNAR REGOLITH & BASALT SURFACE MACRO",
    prompt:
      "16:9 widescreen ultra-photorealistic close-up surface photography strictly referencing official NASA Apollo 11/17 70mm Hasselblad lunar regolith macro photographs: low-angle view across fine silver-grey compacted lunar anorthosite dust, sharp freshly pressed astronaut boot treads, angular dark vesicular basalt rocks, and tiny centimeter-scale micro-craters raked by harsh pure white low-angle sunlight casting ink-black razor shadows, stark pitch-black lunar sky at the upper horizon. Authentic optical film grain and contrast, zero sci-fi effects, zero logos, zero text."
  },
  {
    id: "ns2_05_spacex_raptor_vacuum_plume_orbit",
    category: "SpaceX Vacuum Burn",
    title: "ACT 02/03 — ORBITAL RETRO-BURN VACUUM ENGINE NOZZLE (MVAC/RAPTOR VAC STYLE)",
    prompt:
      "16:9 widescreen ultra-photorealistic spacecraft engineering camera view strictly referencing official SpaceX Falcon 9 MVac and Starship Raptor Vacuum orbital burn onboard footage: tight dramatic view along the side of a brushed stainless-steel and matte-white spacecraft aft skirt showing a large radiatively-cooled dark niobium-alloy vacuum engine bell glowing subtle cherry-orange around its expansion lip while emitting a realistic faint translucent icy-blue-and-white supersonic vacuum exhaust cone against pitch-black space and the stark sunlit cratered lunar farside curve below. Pure authentic onboard flight camera look, zero fake flames, zero logos, zero text."
  },
  {
    id: "ns2_06_lunar_lava_tube_psr_shadow",
    category: "NASA PSR Crater Rim",
    title: "ACT 04 — PERMANENTLY SHADOWED CRATER RIM & HELMET FLOODLIGHTS",
    prompt:
      "16:9 widescreen ultra-photorealistic lunar surface photograph strictly referencing official NASA Artemis South Pole Permanently Shadowed Region (PSR) exploration studies: a lone astronaut in a sleek matte-white SpaceX/NASA-inspired EVA suit standing right on the knife-edge shadow boundary of a massive dark lunar farside crater rim. The astronaut's left shoulder is blasted by blinding pure white grazing sunlight while the deep crater floor ahead plunges into absolute pitch blackness pierced only by two sharp crisp white LED floodlight beams from the astronaut's helmet illuminating jagged basalt boulders and a distant metallic relay beacon. Zero atmospheric mist, zero neon, zero logos, zero text."
  },
  {
    id: "ns2_07_artemis_lunar_rover_ltv",
    category: "NASA Artemis LTV Prop",
    title: "NASA ARTEMIS LTV INSPIRED — LUNAR TERRAIN VEHICLE UTILITY ROVER",
    prompt:
      "16:9 widescreen ultra-photorealistic lunar surface vehicle photograph strictly referencing official NASA Artemis Lunar Terrain Vehicle (LTV) engineering renders: sleek minimalist matte-white and dark-anodized titanium unpressurized two-seat electric lunar utility rover with exposed flexible titanium wire-mesh wheels, gold Kapton thermal foil battery housing, folded white flat-panel communications array, and twin crisp LED mast headlamps parked on a sunlit farside basalt ridge overlooking a vast shadowed crater basin under a pitch-black starless sky. Pure authentic aerospace photography, zero logos, zero text, zero watermarks."
  },
  {
    id: "ns2_08_dragon_visor_reflection_earthrise",
    category: "NASA/SpaceX Hero Portrait",
    title: "ACT 06/07 — EARTHRISE REFLECTED IN GOLD-COPPER EVA HELMET VISOR",
    prompt:
      "16:9 widescreen ultra-photorealistic cinematic close-up documentary portrait strictly referencing official NASA EVA helmet photography and SpaceX Polaris Dawn curved visor optics: tight framing of a lone astronaut's clean matte-white composite EVA helmet against absolute pitch-black lunar space, half lit by razor-sharp pure white lunar sunlight and half in crisp vacuum shadow. Across the pristine curved copper-gold reflective optical visor, a crisp undistorted reflection shows the sunlit grey lunar farside crater horizon, the glowing titanium Space Mailbox console, and a tiny luminous blue-and-white crescent Earth rising above the ridge. Zero logos, zero text, zero watermarks."
  },
  {
    id: "ns2_09_farside_radio_quiet_dish_array",
    category: "NASA LCRT Farside",
    title: "NASA FARSIDE / LCRT INSPIRED — RADIO-QUIET CRATER RELAY ARRAY",
    prompt:
      "16:9 widescreen ultra-photorealistic aerospace landscape photography strictly referencing official NASA NIAC Lunar Crater Radio Telescope (LCRT) and JPL FARSIDE lunar farside mission concepts: wide dramatic shot of a shadowed lunar farside bowl crater fitted with a delicate taut silver wire-mesh parabolic radio receiver dish suspended by precision Kevlar cables from perimeter titanium anchor pylons, paired with a compact gold-Kapton-wrapped telemetry relay outpost on the sunlit crater rim under stark 12-degree grazing sunlight and ink-black vacuum sky. Authentic NASA JPL engineering realism, zero logos, zero text, zero watermarks."
  },
  {
    id: "ns2_10_spacex_crew_quarters_window_earth",
    category: "SpaceX Cupola Ending",
    title: "ENDING A — SPACEX CUPOLA VIEWPORT RECEDING FARSIDE & FULL EARTHRISE",
    prompt:
      "16:9 widescreen ultra-photorealistic first-person spacecraft interior photograph strictly referencing official SpaceX Inspiration4 / Polaris Dawn Dragon glass cupola and NASA Orion window photography: minimalist clean matte-white and dark charcoal carbon-fiber arched spacecraft cupola window frame seen from inside a quiet dimly lit cabin, looking straight out into absolute pitch-black space where the scarred sunlit grey curvature of the lunar farside recedes cleanly at the bottom edge while a breathtaking high-contrast blue-and-white sunlit Earth hangs crisply in the dark void above. Pure optical documentary dynamic range, zero sci-fi HUD clutter, zero logos, zero text, zero watermarks."
  }
];

const WORKER_COUNT = 3;

async function generateOneOnPage(page, job, workerId) {
  const outPath = path.join(OUT_DIR, `${job.id}.png`);
  if (fs.existsSync(outPath) && fs.statSync(outPath).size > 100000) {
    console.log(`[NS2-W${workerId}] SKIP (exists): ${job.id}`);
    return { id: job.id, category: job.category, title: job.title, status: "skipped", path: outPath, bytes: fs.statSync(outPath).size };
  }

  const t0 = Date.now();
  for (let attempt = 1; attempt <= 2; attempt++) {
    try {
      console.log(`[NS2-W${workerId}] START (attempt ${attempt}): ${job.id}`);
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
      console.log(`[NS2-W${workerId}] DONE: ${job.id} (${found.w}x${found.h}, ${buf.length} bytes, ${sec}s)`);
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
      console.log(`[NS2-W${workerId}] WARN (${job.id} attempt ${attempt}): ${err.message}`);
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

const manifestPath = path.join(OUT_DIR, "manifest_pack2.json");
const summary = {
  generatedAt: new Date().toISOString(),
  model: "Google Gemini Web — Nano Banana 3 (NASA Artemis/LRO/LCRT & SpaceX Starship HLS/MVac/Cupola Pack 2 — Zero Third-Party Logos)",
  totalRequested: JOBS.length,
  okCount: results.filter((r) => r.status === "ok" || r.status === "skipped").length,
  failedCount: results.filter((r) => r.status === "failed").length,
  items: results
};
fs.writeFileSync(manifestPath, JSON.stringify(summary, null, 2));
console.log("NASA_SPACEX_PACK2_SUMMARY:", JSON.stringify({ okCount: summary.okCount, failedCount: summary.failedCount, manifestPath }));
