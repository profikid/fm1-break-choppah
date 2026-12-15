// SPDX-License-Identifier: MPL-2.0
// Capture the actual HALF SPEED > STRETCH pad from an emulator build.
// Usage: node run.mjs <emulator-directory> <output.png>
import { spawn } from "node:child_process";
import { mkdirSync } from "node:fs";
import { setTimeout as sleep } from "node:timers/promises";
import { createRequire } from "node:module";
const require = createRequire(import.meta.url);
const puppeteer = require(process.env.PUPPETEER_CORE_PATH || "puppeteer-core");
const [emuDir, output, breakName = "amen"] = process.argv.slice(2);
if (!emuDir || !output) throw new Error("usage: node run.mjs <emulator-directory> <output.png> [amen|think]");
const port = Number(process.env.CAPTURE_PORT || 8765);
const server = spawn("python3", ["-m", "http.server", String(port), "--bind", "127.0.0.1", "--directory", emuDir],
  { stdio: "ignore" });
let browser;
try {
  await sleep(900);
  browser = await puppeteer.launch({ executablePath: process.env.CHROME || "/usr/bin/google-chrome",
    headless: "new", args: ["--no-sandbox", "--autoplay-policy=no-user-gesture-required"] });
  const page = await browser.newPage();
  await page.setViewport({ width: 1440, height: 1100, deviceScaleFactor: 2 });
  page.on("pageerror", e => console.error("emulator page error:", e.message));
  await page.goto(`http://127.0.0.1:${port}/`, { waitUntil: "load" });
  await page.click("#go");
  await page.waitForFunction(() => document.getElementById("start").hidden, { timeout: 30000 });
  await sleep(1200);

  // AMEN is the default bank break. THINK is the next-but-one via the global ALGORITHM selector.
  if (breakName.toLowerCase() === "think") {
    const algorithm = await page.waitForSelector('#controls .hit[aria-label="ALGORITHM"]', { timeout: 10000 });
    await algorithm.focus();
    await page.keyboard.press("ArrowUp");
    await sleep(100);
    await page.keyboard.press("ArrowUp");
    await sleep(500);
  } else if (breakName.toLowerCase() !== "amen") {
    throw new Error(`unsupported capture break: ${breakName}`);
  }

  // Black key 6 is HALF SPEED. Hold it while changing MODE with K1, then RATE with K2.
  const edit = await page.waitForSelector('#controls .hit[aria-label^="EDIT"]', { timeout: 20000 });
  await edit.focus();
  await page.keyboard.down("6");
  await page.waitForFunction(() => {
    const key = [...document.querySelectorAll("#controls .hit")].find(x => x.getAttribute("aria-label")?.startsWith("Black key 6"));
    return key?.getAttribute("aria-label")?.includes("lit");
  }, { timeout: 10000 });

  const k1 = '#controls .hit[aria-label="KNOB 1"]';
  await (await page.waitForSelector(k1, { timeout: 10000 })).focus();
  await page.keyboard.press("ArrowUp");
  await sleep(100);
  await page.keyboard.press("ArrowUp"); // HALF -> DOUBLE -> STRETCH
  await sleep(150);

  const k2 = '#controls .hit[aria-label="KNOB 2"]';
  await (await page.waitForSelector(k2, { timeout: 10000 })).focus();
  // Turn to the maximum supported value. The old build stops at 8x; the PR reaches 32x.
  for (let i = 0; i < 300; i++) await page.keyboard.press("ArrowUp");
  await sleep(700);

  const device = await page.$("#device");
  await device.screenshot({ path: output });
  if (output.includes("-after")) {
    const framesDir = output.replace(/\.png$/, "-frames");
    mkdirSync(framesDir, { recursive: true });
    for (let frame = 0; frame < 8; frame++) {
      await sleep(120);
      await device.screenshot({ path: `${framesDir}/frame-${String(frame).padStart(2, "0")}.png` });
    }
  }
  console.log(JSON.stringify({ output, break: breakName.toUpperCase(), screen: "HALF SPEED / STRETCH", rate: "maximum supported by build" }));
  await page.keyboard.up("6");
} finally {
  if (browser) await browser.close();
  server.kill("SIGTERM");
}
