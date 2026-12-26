'use strict';
// ---------------------------------------------------------------------------
// In-main test harness. Runs REAL navigation against REAL websites, collects
// REAL timings from the Chromium network stack, captures REAL screenshots.
// No invented numbers are possible here by construction: every figure in the
// reports is written by this harness from an actual run.
//
// Plan shape (JSON, path in BB_TEST_PLAN):
// {
//   "name": "smoke",
//   "sites":   [ {"url": "...", "expectTitle": "...", "shot": "file.png"} ],
//   "modes":   [ {"name":"default"}, {"name":"lite-400kbps","throttle":{"latencyMs":300,"downKbps":400},"lite":true} ],
//   "uiShots": [ {"theme":"graphite-glass","glass":"subtle","file":"ui.png"} ]
// }
// ---------------------------------------------------------------------------

const path = require('path');
const fs = require('fs');
const { spawnSync } = require('child_process');

const REPO_ROOT = path.join(__dirname, '..', '..');
const OUT_DIR = process.env.BB_TEST_OUT || path.join(REPO_ROOT, 'browser', 'test-results');
const SHOT_DIR = process.env.BB_TEST_SHOTS || path.join(REPO_ROOT, 'docs', 'screenshots');
const FIXTURES_DIR = path.join(__dirname, 'fixtures');

const sleep = ms => new Promise(r => setTimeout(r, ms));
const withTimeout = (p, ms, label) => Promise.race([
  p, new Promise((_, rej) => setTimeout(() => rej(new Error('timeout: ' + label)), ms)),
]);

async function run(ctx) {
  const planPath = process.env.BB_TEST_PLAN;
  const plan = JSON.parse(fs.readFileSync(planPath, 'utf8'));
  const results = { name: plan.name || path.basename(planPath, '.json'), startedAt: new Date().toISOString(),
    environment: { platform: process.platform, electron: process.versions.electron, chrome: process.versions.chrome, node: process.versions.node },
    glassCap: process.env.BLACKBOX_GLASS_CAP || 'full', sites: [], uiShots: [], failures: [] };

  const { win, chromeView, tabManager, settingsStore, netaccel, ses, app } = ctx;

  fs.mkdirSync(OUT_DIR, { recursive: true });
  fs.mkdirSync(SHOT_DIR, { recursive: true });

  // Full-window capture of a real run: the window fills the Xvfb screen, so
  // a screen capture IS the window capture — chrome header + live page.
  async function waitForVisible(ms = 10000) {
    const t0 = Date.now();
    while (!win.isVisible()) {
      if (Date.now() - t0 > ms) throw new Error('window never became visible');
      await sleep(100);
    }
    await sleep(400); // first composited frames
  }

  // Per-view capture is the reliable path in software-composited containers:
  // desktopCapturer can grab a frame before a heavy page has painted. We poll
  // each view's own composited frame until the content region shows real
  // painted variety — a real paint signal, not a guessed delay.
  function diversityOf(img) {
    const size = img.getSize();
    const b = img.toBitmap(); // 32bpp
    const seen = new Set();
    for (let y = 0; y < size.height; y += 7) {
      for (let x = 3; x < size.width; x += 53) {
        const i = (y * size.width + x) * 4;
        seen.add(b[i] + ',' + b[i + 1] + ',' + b[i + 2]);
        if (seen.size > 400) return seen.size;
      }
    }
    return seen.size;
  }

  async function captureView(wc, label) {
    let best = null;
    for (let attempt = 0; attempt < 8; attempt++) {
      await sleep(attempt === 0 ? 400 : 700);
      let img = null;
      try {
        img = await withTimeout(wc.capturePage(), 8000, 'capturePage ' + label);
      } catch (e) { continue; }
      if (!img || img.isEmpty()) continue;
      const div = diversityOf(img);
      if (!best || div > best.div) best = { img, div };
      if (div >= 20) break;
    }
    return best || { img: null, div: 0 };
  }

  // The page compositor's own frames — the strongest real-paint signal.
  // Subscribed BEFORE the first paint (static pages never repaint, so a late
  // subscription would hang). Collects frames until one shows real painted
  // variety; otherwise resolves with the best frame seen at timeout.
  function subscribeFrames(wc, timeoutMs = 30000) {
    return new Promise((resolve, reject) => {
      let done = false;
      let best = null;
      const finish = (fn, arg) => {
        if (done) return;
        done = true;
        try { wc.endFrameSubscription(); } catch (e) {}
        fn(arg);
      };
      try {
        wc.beginFrameSubscription(image => {
          try {
            if (done || !image || image.isEmpty()) return;
            const d = diversityOf(image);
            if (!best || d > best.div) {
              best = { img: image, div: d };
              console.log('[shot-dbg] frame', JSON.stringify(image.getSize()), 'div=', d);
            }
            if (d >= 20) finish(resolve, best);
          } catch (err) { console.log('[shot-dbg] frame callback error:', err.message); }
        });
      } catch (e) { return finish(reject, e); }
      setTimeout(() => {
        if (best) finish(resolve, best);
        else finish(reject, new Error('no composited frame within ' + timeoutMs + 'ms'));
      }, timeoutMs);
    });
  }

  async function captureTabContent(frameP) {
    if (frameP) {
      try {
        const r = await frameP;
        return r;
      } catch (e) {
        console.log('[shot-dbg] early frame subscription failed (' + e.message + '), falling back to capturePage');
      }
    }
    return captureView(tabManager.active().view.webContents, 'tab');
  }

  async function captureWindow(file, frameP) {
    const content = await captureTabContent(frameP);
    const chrome = await captureView(chromeView.webContents, 'chrome');
    if (!content.img || !chrome.img) throw new Error('capture returned nothing');
    const tmpC = '/tmp/blackbox-content-' + process.pid + '.png';
    const tmpH = '/tmp/blackbox-chrome-' + process.pid + '.png';
    fs.writeFileSync(tmpC, content.img.toPNG());
    fs.writeFileSync(tmpH, chrome.img.toPNG());
    const out = path.join(SHOT_DIR, file);
    const st = spawnSync('python3', [path.join(__dirname, 'stitch.py'), tmpH, tmpC, out], { encoding: 'utf8' });
    fs.rmSync(tmpC, { force: true }); fs.rmSync(tmpH, { force: true });
    if (st.status !== 0 || !fs.existsSync(out) || fs.statSync(out).size < 4096) {
      throw new Error('stitch failed: ' + (st.stderr || st.stdout || st.status));
    }
    if (content.div < 20) console.log('[shot-dbg] low tab content diversity', content.div, file);
    return file;
  }

  async function captureActive(file, frameP) {
    try {
      if (process.env.BB_TEST_DEBUG) {
        const tab = tabManager.active();
        const dom = await tab.view.webContents.executeJavaScript(
          `(() => { try { return JSON.stringify({url: location.href, bodyLen: document.body ? document.body.innerHTML.length : -1, head: document.body ? document.body.innerHTML.slice(0, 220) : ''}); } catch (e) { return String(e); } })()`
        );
        console.log('[dom-dbg]', dom);
      }
      return await captureWindow(file, frameP);
    }
    catch (e) { results.failures.push('capture ' + file + ': ' + e.message); return null; }
  }

  async function measureSite(site, mode) {
    // ${FIXTURES} plans resolve to the blackbox://fixture protocol host (the
    // sandboxed tab renderer cannot navigate to file:// URLs).
    const url = String(site.url).includes('${FIXTURES}')
      ? String(site.url).replace('${FIXTURES}', 'blackbox://fixture')
      : site.url;
    const rec = { mode: mode.name, url, ok: false };
    const t0 = Date.now();
    let tab, frameP = null;
    try {
      tab = tabManager.createTab(url, true);
      // Subscribe before the page's first paint — static pages never repaint,
      // so this is the only reliable way to catch their real composited frame.
      frameP = subscribeFrames(tab.view.webContents).catch(e => { throw e; });
      await withTimeout(new Promise((resolve, reject) => {
        const onEv = (ev) => { if (ev.type === 'loading' && ev.data === false && ev.tabId === tab.id) { cleanup(); resolve(); } };
        const cleanup = () => tabManager.removeListener('tab-event', onEv);
        tabManager.on('tab-event', onEv);
        setTimeout(() => { cleanup(); reject(new Error('load timeout')); }, 45000);
      }), 50000, 'load ' + site.url);
      rec.ok = true;
      rec.totalMs = Date.now() - t0;
      rec.title = tab.title;
      rec.finalUrl = tab.url;

      const js = `(() => {
        try {
          const n = performance.getEntriesByType('navigation')[0] || {};
          const res = performance.getEntriesByType('resource');
          return {
            ttfbMs: Math.round(n.responseStart || 0),
            domContentLoadedMs: Math.round(n.domContentLoadedEventEnd || 0),
            loadEventMs: Math.round(n.loadEventEnd || 0),
            requests: res.length + 1,
            transferBytes: (n.transferSize || 0) + res.reduce((s, r) => s + (r.transferSize || 0), 0),
          };
        } catch (e) { return { error: String(e) }; }
      })()`;
      rec.timings = await tab.view.webContents.executeJavaScript(js);
      if (site.expectTitle && !tab.title.toLowerCase().includes(site.expectTitle.toLowerCase())) {
        rec.expectFail = true; results.failures.push(`title mismatch: got "${tab.title}", expected ~"${site.expectTitle}"`);
      }
      if (site.shot) rec.shot = await captureActive(site.shot, frameP);
    } catch (e) {
      rec.ok = false; rec.error = String(e.message || e);
      results.failures.push(`${mode.name} ${site.url}: ${rec.error}`);
    } finally {
      try { if (tab) tabManager.close(tab.id); } catch (e) {}
    }
    return rec;
  }

  // Mode selection: when BB_TEST_MODE_INDEX is set, only that mode runs in
  // this launch. The run-modes wrapper launches the app once per mode with a
  // FRESH data dir each time, so every mode starts cold — comparisons stay
  // honest (no cross-mode cache pollution).
  let modes = plan.modes || [{ name: 'default' }];
  if (process.env.BB_TEST_MODE_INDEX != null) {
    const idx = parseInt(process.env.BB_TEST_MODE_INDEX, 10);
    modes = [modes[idx]];
    results.name = results.name + '-' + modes[0].name;
  }
  for (const mode of modes) {
    // Mode setup: throttling via Chromium network emulation (real, in-stack).
    if (mode.throttle) {
      ses.enableNetworkEmulation({
        latency: mode.throttle.latencyMs || 0,
        downloadThroughput: (mode.throttle.downKbps || 0) * 1000 / 8,
        uploadThroughput: (mode.throttle.upKbps || 0) * 1000 / 8,
      });
    } else {
      ses.disableNetworkEmulation();
    }
    const prevLite = settingsStore.get().lite;
    if (mode.lite != null) { settingsStore.set({ lite: mode.lite }); netaccel.setEnabled(mode.lite); }

    for (const site of plan.sites || []) {
      results.sites.push(await measureSite(site, mode));
      await sleep(300);
    }
    // Real Lite-Mode effect measurement: cancelled tracker requests this mode.
    results.netStats = results.netStats || [];
    results.netStats.push({ mode: mode.name, ...netaccel.stats() });
    // restore
    if (mode.lite != null) { settingsStore.set({ lite: prevLite }); netaccel.setEnabled(prevLite); }
    if (mode.throttle) ses.disableNetworkEmulation();
  }

  // UI shots across themes (chrome header + NTP), with mechanical glass caps.
  for (const shot of plan.uiShots || []) {
    try {
      settingsStore.set({ theme: shot.theme, glass: shot.glass });
      ctx.applyTheme();
      await sleep(600); // token push + re-render of the internal page
      const file = await captureWindow(shot.file, null);
      results.uiShots.push({ theme: shot.theme, glass: shot.glass, file });
    } catch (e) { results.failures.push('uiShot ' + shot.file + ': ' + String(e.message || e)); }
  }

  // restore default settings for the repo-checked-in state
  settingsStore.set({ theme: 'graphite-glass', glass: 'subtle' });

  const out = path.join(OUT_DIR, results.name + '.json');
  fs.writeFileSync(out, JSON.stringify(results, null, 2));
  const pass = results.sites.filter(s => s.ok && !s.expectFail).length;
  console.log(`HARNESS-DONE plan=${results.name} sites=${results.sites.length} pass=${pass} shots=${results.uiShots.filter(u => u.file).length} failures=${results.failures.length}`);
  app.exit(results.failures.length && pass === 0 ? 1 : 0);
}

module.exports = { run };
