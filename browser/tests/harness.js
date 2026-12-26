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

  async function captureScreen(file) {
    const { desktopCapturer } = require('electron');
    await waitForVisible();
    await sleep(500); // let frames composite
    const sources = await desktopCapturer.getSources({
      types: ['screen'], thumbnailSize: { width: 1440, height: 900 },
    });
    if (!sources.length) throw new Error('no screen source');
    const png = sources[0].thumbnail.toPNG();
    if (process.env.BB_TEST_DEBUG) {
      fs.writeFileSync('/tmp/blackbox-screen-dbg.png', png);
      console.log('[shot-dbg]', win.isVisible(), win.getContentSize(), 'bytes=', png.length, 'sources=', sources.length);
    }
    if (png.length < 4096) throw new Error('suspiciously small capture');
    fs.writeFileSync(path.join(SHOT_DIR, file), png);
    return file;
  }

  async function captureActive(file) {
    try {
      if (process.env.BB_TEST_DEBUG) {
        const tab = tabManager.active();
        const dom = await tab.view.webContents.executeJavaScript(
          `(() => { try { return JSON.stringify({url: location.href, bodyLen: document.body ? document.body.innerHTML.length : -1, head: document.body ? document.body.innerHTML.slice(0, 220) : ''}); } catch (e) { return String(e); } })()`
        );
        console.log('[dom-dbg]', dom);
      }
      return await captureScreen(file);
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
    let tab;
    try {
      tab = tabManager.createTab(url, true);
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
      if (site.shot) rec.shot = await captureActive(site.shot);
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
      const file = await captureScreen(shot.file);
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
