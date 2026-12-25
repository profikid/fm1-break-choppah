/* CHOPPAH's own step around an install (fm1.toml install_app; fm1-base web/installer.html APP).
   The four factory breaks stay in firmware. After the firmware is running, add the separate six-break Classic
   Breaks pack only if the FM-1's user-pack storage is empty. Never replace an existing user pack. */
(() => {
  const CLASSIC_ID = "b06a4d4e-6a4d-4a3f-9f2a-6b2d0c4a2026";   /* tools/build_classic_bonus.mjs, and the pack on the hub */
  const COLOURS = ["#FFB846", "#E8881E", "#FFFFFF", "#96DCFF", "#78E6A0", "#FF8470"];
  function confetti() {
    const still = window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;
    const c = document.createElement("canvas");
    c.setAttribute("aria-hidden", "true");
    c.style.cssText = "position:fixed;inset:0;width:100vw;height:100vh;pointer-events:none;z-index:2147483647";
    document.body.appendChild(c);
    const dpr = Math.min(2, window.devicePixelRatio || 1);
    const W = () => window.innerWidth, H = () => window.innerHeight;
    const size = () => { c.width = Math.round(W() * dpr); c.height = Math.round(H() * dpr); };
    size();
    window.addEventListener("resize", size);
    const g = c.getContext("2d");
    const rnd = (a, b) => a + Math.random() * (b - a);
    const bits = [];
    const burst = (x, y, n, dir) => {
      for (let i = 0; i < n; i++) {
        const a = dir + rnd(-0.5, 0.5), v = rnd(14, 28) * Math.min(1.4, Math.max(0.7, H() / 800));
        bits.push({ x, y, vx: Math.cos(a) * v, vy: Math.sin(a) * v, w: rnd(6, 11), h: rnd(3, 6),
                    r: rnd(0, Math.PI * 2), vr: rnd(-0.3, 0.3), wob: rnd(0, Math.PI * 2),
                    col: COLOURS[(Math.random() * COLOURS.length) | 0] });
      }
    };
    burst(0, H() * 0.75, 110, -Math.PI / 3);
    burst(W(), H() * 0.75, 110, -Math.PI * 2 / 3);
    for (let i = 0; i < 90; i++) burst(rnd(0, W()), rnd(-H() * 0.4, -10), 1, Math.PI / 2);
    if (still) for (const b of bits) { b.x = rnd(0, W()); b.y = rnd(0, H()); }
    const LIFE = still ? 2500 : 5000, t0 = performance.now();
    let last = t0;
    const frame = (now) => {
      const t = now - t0, dt = Math.min(2.5, (now - last) / 16.7);
      last = now;
      g.setTransform(dpr, 0, 0, dpr, 0, 0);
      g.clearRect(0, 0, W(), H());
      g.globalAlpha = t > LIFE - 800 ? Math.max(0, (LIFE - t) / 800) : 1;
      for (const b of bits) {
        if (!still) {
          b.vy += 0.25 * dt;
          b.vx *= Math.pow(0.975, dt);
          b.vy *= Math.pow(0.975, dt);
          if (b.vy > 3.2) b.vy = 3.2;
          b.wob += 0.12 * dt;
          b.x += (b.vx + Math.sin(b.wob) * 0.8) * dt;
          b.y += b.vy * dt;
          b.r += b.vr * dt;
        }
        g.save(); g.translate(b.x, b.y); g.rotate(b.r); g.scale(1, Math.cos(b.wob));
        g.fillStyle = b.col; g.fillRect(-b.w / 2, -b.h / 2, b.w, b.h); g.restore();
      }
      if (t < LIFE) requestAnimationFrame(frame);
      else { window.removeEventListener("resize", size); c.remove(); }
    };
    requestAnimationFrame(frame);
  }

  async function installClassicBonus(midi, ui) {
    const [{ FM1Link }, P] = await Promise.all([
      import("/installer/fm1link.js"), import("/installer/chpk.js"),
    ]);
    const link = await FM1Link.open(midi);
    if (!link) {
      ui.say("Firmware installed. The Classic Breaks pack was not installed because the FM-1 could not be found over MIDI. Reconnect it and install the pack from the Hub.");
      return;
    }
    try {
      const status = await link.status();
      /* the hub's own pack step may just have installed it (choppah-hub src/releasepack.js), or an earlier update did */
      if (status.pack && status.pack.id === CLASSIC_ID) {
        ui.progress(100);
        ui.say("Done. CHOPPAH and the Classic Breaks pack are on the FM-1.");
        return;
      }
      if (status.playing) {
        ui.say("Firmware installed. Classic Breaks was skipped because the FM-1 is playing. Stop playback and install the pack from the Hub.");
        return;
      }
      if (status.breaks.length || status.counts.some((n) => n > 0)) {
        const existing = status.pack && status.pack.name ? `“${status.pack.name}”` : "an existing user pack";
        ui.say(`Firmware installed. Classic Breaks was skipped: ${existing} is already on the FM-1. Nothing was overwritten. Back up or remove that pack yourself, then download /firmware/classic-breaks.chpk and import it from the Hub.`);
        return;
      }
      if (status.proto < 2) {
        ui.say("Firmware installed. This FM-1 firmware cannot install packs; update to CHOPPAH 1.6 or later, then install Classic Breaks from the Hub.");
        return;
      }
      ui.say("Installing the six-break Classic Breaks bonus pack…");
      const response = await fetch("/firmware/classic-breaks.bin", { cache: "no-store" });
      if (!response.ok) throw new Error(`Classic Breaks bank download failed (HTTP ${response.status})`);
      const bank = new Uint8Array(await response.arrayBuffer());
      const bytes = P.buildPack({ bank, meta: {
        id: CLASSIC_ID,
        name: "CLASSIC BREAKS",
        author: "CHOPPAH",
        author_full: "CHOPPAH",
        description: "Six classic funk and breakbeat breaks: The Worm, Cold Sweat, Hot Pants, Sport, Life Could and New Day.",
        tags: ["classics", "breaks", "funk"],
      } });
      const pack = P.parsePack(bytes);
      const images = P.installImages(pack, status.proto, status.caps);
      await link.install(images, (fraction, message) => {
        ui.progress(fraction * 100);
        ui.say(`Classic Breaks: ${message}`);
      }, "CLASSIC BREAKS");
      ui.say("Firmware and the six-break Classic Breaks pack are installed. Your embedded factory bank is unchanged.");
    } finally {
      link.close();
    }
  }

  return {
    after: async (midi, ui) => {
      try {
        await installClassicBonus(midi, ui);
      } catch (e) {
        ui.say(`Firmware installed, but the Classic Breaks pack could not be installed: ${e && e.message || e}. Your existing data was not intentionally replaced.`);
        ui.log(String(e && e.stack || e));
      }
      confetti();
    },
  };
})()
