import fs from "fs";
import path from "path";

const OUT_DIR = "/Users/mekzenx2/Documents/ChatGPT/PICO比赛/assets_nano3";
fs.mkdirSync(OUT_DIR, { recursive: true });

const JOBS = [
  {
    id: "prop_02_space_mailbox_turnaround",
    category: "Hero Prop Turnaround",
    title: "SPACE MAILBOX TERMINAL (太空邮箱)",
    prompt:
      "16:9 widescreen high-resolution 3D game asset orthographic turnaround concept sheet on a clean dark charcoal aerospace studio background, arranged cleanly into three uncropped views side-by-side: left is 01. FRONT VIEW elevation, center is 02. SIDE VIEW elevation, right is 03. 3/4 PERSPECTIVE VIEW. Top thin technical header text: FARSIDE DRIFT // SPACE MAILBOX TERMINAL // 3D MODELING REFERENCE SHEET. Subject is an iconic hard sci-fi hero prop from the lunar VR game FARSIDE DRIFT: a weathered brushed titanium and matte white Apollo-era lunar communication outpost monolith standing 1.6 meters tall. Features a recessed warm amber vector CRT telemetry screen displaying a T+1.28s light-delay radio waveform, chunky EVA-glove-friendly guarded toggle switches, a mechanical magnetic data cassette cartridge slot, a heavy illuminated emerald-green TRANSMIT pull-lever handle on the right side, gold Kapton thermal foil lining the base pedestal, and a compact directional S-band helical antenna mast on top with fine lunar regolith dust on the lower edges. Clean diffused studio lighting, razor-sharp hard-surface silhouettes suitable for 3D modeling and Tripo Image-to-3D reference, no watermarks."
  },
  {
    id: "prop_03_eva_helmet_wrist_turnaround",
    category: "Hero Prop Turnaround",
    title: "EVA HELMET & WRIST TELEMETRY CUFF",
    prompt:
      "16:9 widescreen high-resolution 3D game asset orthographic turnaround concept sheet on a clean dark charcoal aerospace studio background, arranged cleanly into three uncropped views side-by-side: left is 01. FRONT VIEW, center is 02. SIDE VIEW, right is 03. 3/4 PERSPECTIVE VIEW, plus a clean bottom-right inset showing the matching forearm wrist telemetry cuff. Top thin technical header text: FARSIDE DRIFT // EVA HELMET & WRIST TELEMETRY CUFF // 3D MODELING REFERENCE SHEET. Subject is a hard sci-fi Apollo/First Man inspired lunar EVA spacesuit helmet and matching VR wrist telemetry cuff: scratched matte ceramic-white composite shell, retractable reflective gold thermal sun visor over clear polycarbonate bubble, dual recessed cheek-mounted LED floodlights, anodized titanium neck locking ring with braided telemetry cables, and an armored forearm cuff displaying a glowing crisp cyan-amber diegetic holographic oxygen and signal gauge. Clean studio lighting, razor-sharp silhouette, no watermarks."
  },
  {
    id: "prop_04_lander_console_turnaround",
    category: "Hero Prop Turnaround",
    title: "LANDER RETRO-BURN COCKPIT CONSOLE",
    prompt:
      "16:9 widescreen high-resolution 3D game asset orthographic turnaround concept sheet on a clean dark charcoal aerospace studio background, arranged cleanly into three uncropped views side-by-side: left is 01. FRONT VIEW, center is 02. SIDE VIEW, right is 03. 3/4 PERSPECTIVE VIEW. Top thin technical header text: FARSIDE DRIFT // RETRO-BURN COCKPIT CONSOLE // 3D MODELING REFERENCE SHEET. Subject is a hard sci-fi lunar lander flight control console engineered for tactile VR controller interaction: dark gunmetal milled aluminum instrument housing with bolted corner brackets, twin knurled titanium retro-burn throttle levers on mechanical detent tracks, a central mechanical 8-ball attitude indicator gyro, rows of red-guarded metal toggle switches with worn stencil decals, and recessed amber-cyan avionics displays showing delta-V, altitude, and fuel pressure. Realistic Apollo-meets-modern aerospace wear, clean studio lighting, no watermarks."
  },
  {
    id: "prop_05_lunar_lander_exterior_turnaround",
    category: "Hero Prop Turnaround",
    title: "SELENE-IV LUNAR LANDER EXTERIOR",
    prompt:
      "16:9 widescreen high-resolution 3D game asset orthographic turnaround concept sheet on a clean dark charcoal aerospace studio background, arranged cleanly into three uncropped views side-by-side: left is 01. FRONT VIEW, center is 02. SIDE VIEW, right is 03. 3/4 PERSPECTIVE VIEW. Top thin technical header text: FARSIDE DRIFT // SELENE-IV LUNAR LANDER // 3D MODELING REFERENCE SHEET. Subject is a compact single-pilot hard sci-fi lunar lander spacecraft inspired by Apollo LM and First Man aerospace realism: angular dark-titanium and matte-ceramic pressurized ascent cabin with two trapezoidal tinted quartz cockpit viewports, reaction control thruster quads, wrapped crinkled gold and silver Kapton multi-layer thermal insulation across the octagonal descent engine stage, four articulated tubular titanium landing legs with wide circular lunar dish footpads dusted with grey regolith, and a folded dorsal S-band parabolic antenna. Clean studio lighting, sharp modeling silhouette, no watermarks."
  },
  {
    id: "act01_orbital_wake_keyart",
    category: "7-Act Storyboard Key Art",
    title: "ACT 01 — ORBITAL WAKE",
    prompt:
      "16:9 widescreen cinematic hard sci-fi VR game concept key art in the visual realism of First Man and Gravity: first-person perspective from inside a cramped, authentic lunar lander cockpit drifting in low lunar orbit. Through the angled bolted quartz cockpit window, harsh raking sunlight illuminates the razor-sharp silver-grey cratered horizon of the lunar farside against an ink-black void. Inside the shadowy cockpit, warm amber instrument panel gauges, mechanical toggle guards, and a subtle translucent cyan diegetic OpenXR orbital trajectory overlay cast soft glow onto weathered aluminum struts and a few zero-gravity drifting cabin dust motes. Photorealistic Unreal Engine 5 cinematic lighting, anamorphic depth, zero text, zero watermarks."
  },
  {
    id: "act03_retro_burn_touchdown_keyart",
    category: "7-Act Storyboard Key Art",
    title: "ACT 03 — MANUAL RETRO-BURN TOUCHDOWN",
    prompt:
      "16:9 widescreen cinematic hard sci-fi concept key art in the realism of First Man and Interstellar: dramatic wide exterior shot of a gold-Kapton-wrapped single-pilot lunar lander performing a tense manual retro-burn 12 meters above the dark jagged crater floor of the lunar South Pole-Aitken Basin. A luminous pale-amber descent engine exhaust plume blasts radial sheets of fine silver-grey lunar regolith dust across the crater floor, backlit by razor-sharp low-angle sunlight from the lunar horizon against a stark pitch-black sky. Crisp long crater shadows, volumetric backlit dust rays, realistic spacecraft engineering detail, zero text, zero watermarks."
  },
  {
    id: "act06_earth_reply_signal_keyart",
    category: "7-Act Storyboard Key Art",
    title: "ACT 06 — EARTH REPLY (T+1.28s)",
    prompt:
      "16:9 widescreen cinematic hard sci-fi concept key art: intimate over-the-shoulder shot of a solitary astronaut in a weathered white Apollo-style lunar EVA suit standing on a basalt ridge of the lunar farside next to the illuminated titanium Space Mailbox communication terminal. The console's amber vector CRT screen and delicate projected cyan-amber holographic audio waveform bloom brightly in the vacuum dusk, reflecting across the astronaut's curved gold visor as an incoming Earth reply signal locks in after 1.28 seconds of light-delay. In the misty star-dusted distance across the shadowed crater basin, three aligned relay beacons glow tiny warm amber dots along the crater rim. Emotional solitude, photorealistic UE5 lighting, zero text, zero watermarks."
  },
  {
    id: "act07_ending_a_orbital_return",
    category: "3-Ending Cinematic Key Art",
    title: "ENDING A — ORBITAL RETURN",
    prompt:
      "16:9 widescreen cinematic hard sci-fi concept key art for Game Ending A: triumphant ascent stage of a weathered titanium lunar lander igniting off its gold-foil descent base on the lunar farside crater floor, shooting upward into the deep black cosmos on a brilliant tight golden-white rocket plume. High above the jagged sunlit lunar farside horizon, a luminous crescent blue-and-white Earth begins to rise into view for the first time after the farside blackout. Crisp vacuum shadows, glowing debris motes, awe-inspiring cinematic composition, zero text, zero watermarks."
  },
  {
    id: "act07_ending_b_farside_watch",
    category: "3-Ending Cinematic Key Art",
    title: "ENDING B — FARSIDE WATCH",
    prompt:
      "16:9 widescreen cinematic hard sci-fi concept key art for Game Ending B: quiet, poetic wide shot of a lone lunar astronaut standing motionless beside the glowing amber Space Mailbox outpost on a dramatic lunar farside crater ridge. Below in the deep shadow basin, the landed spacecraft sits peacefully dormant while three repaired titanium relay beacons pulse soft synchronized amber-cyan lights across the dark lunar ridges. Overhead, an immense crystalline band of the Milky Way arches across the pitch-black lunar sky, rim-lighting the astronaut's helmet and gold visor. Deep atmospheric solitude and serene permanence, photorealistic Unreal Engine 5 lighting, zero text, zero watermarks."
  },
  {
    id: "act07_ending_c_drift_beacon",
    category: "3-Ending Cinematic Key Art",
    title: "ENDING C — DRIFT BEACON",
    prompt:
      "16:9 widescreen cinematic hard sci-fi concept key art for Game Ending C: dramatic low-angle twilight shot along the razor-sharp lunar farside day-night terminator line. A solitary weathered titanium Lunar Relay Beacon with gold Kapton thermal foil stands anchored on an ancient crater ledge, its parabolic wire-mesh dish aimed skyward emitting a subtle, serene volumetric cyan-amber radio telemetry light cone into the infinite starfield as the lone lander's distant navigation strobe fades into lunar orbit above. Haunting, iconic hard sci-fi finale, photorealistic cinematography, zero text, zero watermarks."
  },
  {
    id: "env_01_farside_crater_layout_plate",
    category: "Level & Environment Blueprint",
    title: "400M FARSIDE CRATER PLAYFIELD CONCEPT PLATE",
    prompt:
      "16:9 widescreen high-resolution architectural and game level design isometric aerial concept plate of a 400-meter lunar farside crater gameplay arena in the South Pole-Aitken Basin, presented on a clean dark obsidian aerospace tactical frame. Shows realistic sculpted lunar basalt crater terrain bathed in low-angle raking sunlight with crisp shadows, featuring five clearly distinguishable landmarks connected by subtle luminous amber-cyan tactical traversal sightlines: a flat central Lander Touchdown Zone with the landed spacecraft, three elevated rocky outcrop ridges holding glowing Relay Beacons Alpha, Beta, and Gamma, and a dramatic high crater rim overlook holding the Space Mailbox Outpost. Clean aerospace topographic contour overlay lines, high-contrast studio presentation suitable for a game design portfolio and Figma architecture board, no watermarks."
  },
  {
    id: "ui_01_pico_spatial_cockpit_hud",
    category: "Spatial UI & OpenXR Concept",
    title: "PICO OS 6 DIEGETIC SPATIAL HUD CONCEPT",
    prompt:
      "16:9 widescreen hard sci-fi VR Spatial UI & HUD concept art demonstrating a PICO 4 Ultra OpenXR first-person helmet and cockpit view looking out onto the lunar farside surface. Ultra-crisp curved diegetic holographic telemetry glass panels float ergonomically in stereo 3D space at arm's reach with zero screen clutter: left panel displays a glowing cyan-amber 3D wireframe lunar orbital arc and retro-burn delta-V gauge, center-bottom displays an analog-digital Space Mailbox T+1.28s light-delay acoustic waveform bar, and right panel shows three relay beacon alignment lock rings. Subtle Fresnel glass edge glow, fine amber scanlines, authentic dark space background, high-legibility aerospace HUD design for VR optics, no watermarks."
  },
  {
    id: "shader_01_lunar_regolith_pbr_sheet",
    category: "Shader & PBR Material Study",
    title: "UE 5.5 SHADER & PBR MATERIAL BALL SHEET",
    prompt:
      "16:9 widescreen Unreal Engine 5.5 technical material and shader showcase sheet on a clean dark slate studio grid, displaying four large high-detail PBR shader spheres side-by-side in clean horizontal alignment with crisp lighting: Sphere 1 is fine grey lunar anorthosite regolith rock with realistic retro-reflective micro-glint dust; Sphere 2 is deeply crinkled metallic gold Kapton aerospace thermal foil with anisotropic specular highlights; Sphere 3 is a translucent glowing cyan-amber Fresnel spatial hologram shader with fine horizontal scanlines and chromatic edge rim; Sphere 4 is weathered matte ceramic-titanium spacecraft hull plating with micrometeorite pitting and panel seam bolts. Clean AAA Unreal Engine material look-dev presentation, crisp subtle minimal bottom captions, no watermarks."
  },
  {
    id: "promo_01_farside_drift_key_banner",
    category: "Competition Showcase Banner",
    title: "FARSIDE DRIFT SHOWCASE WIDE BANNER (TEXT-FREE)",
    prompt:
      "16:9 widescreen ultra-cinematic text-free hero showcase illustration for the hard sci-fi lunar VR game FARSIDE DRIFT: breathtaking wide lunar farside vista combining all signature visual icons in one museum-grade composition. In the right foreground, a lone astronaut in a weathered white Apollo-era EVA suit touches the glowing emerald-amber transmit lever of the titanium Space Mailbox terminal; across the sunlit crater ridge in the midground stands a gold-Kapton Lunar Relay Beacon dish aligned toward space beside the landed Selene-IV lander; above the razor-sharp silver lunar horizon hangs a dramatic crescent blue Earth emerging from deep space blackness under grazing solar rim light. Photorealistic Unreal Engine 5 cinematography, zero text, zero logos, zero watermarks."
  }
];

const WORKER_COUNT = 3;

async function generateOneOnPage(page, job, workerId) {
  const outPath = path.join(OUT_DIR, `${job.id}.png`);
  if (fs.existsSync(outPath) && fs.statSync(outPath).size > 100000) {
    console.log(`[W${workerId}] SKIP (exists): ${job.id}`);
    return { id: job.id, status: "skipped", path: outPath, bytes: fs.statSync(outPath).size };
  }

  const t0 = Date.now();
  for (let attempt = 1; attempt <= 2; attempt++) {
    try {
      console.log(`[W${workerId}] START (attempt ${attempt}): ${job.id}`);
      await page.goto("https://gemini.google.com/image", { waitUntil: "domcontentloaded" });
      await new Promise((r) => setTimeout(r, 3500));

      // Wait for prompt textbox to be ready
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

      // Record baseline large images before submitting (should be 0 on /image)
      const baselineSrcs = await page.evaluate(() =>
        [...document.querySelectorAll("img")]
          .filter((im) => im.complete && im.naturalWidth >= 512)
          .map((im) => im.src)
      );

      // Focus & insert prompt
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

      // Click send button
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
      if (!sent) {
        await page.keyboard.press("Enter");
      }

      // Poll up to 110s for new generated image >= 512px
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
            // Check for explicit refusal / error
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
            return {
              ready: true,
              w: im.naturalWidth,
              h: im.naturalHeight,
              dataUrl
            };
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
      console.log(`[W${workerId}] DONE: ${job.id} (${found.w}x${found.h}, ${buf.length} bytes, ${sec}s)`);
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
      console.log(`[W${workerId}] WARN (${job.id} attempt ${attempt}): ${err.message}`);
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

// Close temporary worker tabs p5/p6
for (const ep of extraPages) {
  try {
    await ep.close();
  } catch (e) {}
}

// Write manifest
const manifestPath = path.join(OUT_DIR, "manifest.json");
const summary = {
  generatedAt: new Date().toISOString(),
  model: "Google Gemini Web — Nano Banana 3 (ego-browser Profile 1)",
  totalRequested: JOBS.length + 1,
  prop01PreGenerated: path.join(OUT_DIR, "prop_01_relay_beacon_turnaround.png"),
  okCount: results.filter((r) => r.status === "ok" || r.status === "skipped").length + 1,
  failedCount: results.filter((r) => r.status === "failed").length,
  items: results
};
fs.writeFileSync(manifestPath, JSON.stringify(summary, null, 2));
console.log("BATCH_SUMMARY:", JSON.stringify({ okCount: summary.okCount, failedCount: summary.failedCount, manifestPath }));
