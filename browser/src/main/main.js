'use strict';
// ---------------------------------------------------------------------------
// Blackbox browser — main process (sandbox-first build track).
//
// Layout contract: the tab view spans the FULL window; the chrome header
// view (84 px) floats above it, so glass levels alpha-blend over live page
// content exactly like the views-layer contract in the C++ integration.
// ---------------------------------------------------------------------------

const { app, BaseWindow, WebContentsView, ipcMain, session, protocol, shell, Menu, nativeImage } = require('electron');
const path = require('path');
const fs = require('fs');

const themes = require('./lib/themes');
const engines = require('./lib/engines');
const { TabManager } = require('./lib/tabs');
const { History, Bookmarks, Settings } = require('./lib/store');
const { NetAccelerator } = require('./lib/netaccel');
const { initRuntime } = require('./lib/runtime');

const HEADER_H = 84;
const IS_TEST = !!process.env.BB_TEST_PLAN;

// Container/sandbox-safe Chromium switches. In the test harness these are
// required; on a real desktop they are harmless defaults.
if (IS_TEST) {
  app.commandLine.appendSwitch('no-sandbox');
  // Restricted-container child processes may not inherit the /dev/shm mount
  // through the zygote; spawning renderers directly fixes shared memory.
  app.commandLine.appendSwitch('no-zygote');
  // capturePage needs continuously composited frames in headless containers.
  app.commandLine.appendSwitch('disable-backgrounding-occluded-windows');
  app.commandLine.appendSwitch('disable-renderer-backgrounding');
  if (process.env.BLACKBOX_GLASS_CAP === 'none') app.commandLine.appendSwitch('disable-gpu');
}

// Keep the real Chromium UA minus the Electron token (real-engine honesty:
// sites see a Chrome-compatible UA from the same Blink engine).
app.userAgentFallback = app.userAgentFallback.replace(/\s?Electron\/[\d.]+/, '');

// Custom scheme for internal pages (new tab / history / bookmarks) — served
// through protocol.handle below.
protocol.registerSchemesAsPrivileged([
  { scheme: 'blackbox', privileges: { standard: true, secure: true, supportFetchAPI: true } },
]);

if (!app.requestSingleInstanceLock()) { app.quit(); }

app.whenReady().then(() => {
  // App data lives inside the project workspace (sandbox-friendly), not $HOME.
  const dataDir = process.env.BLACKBOX_DATA_DIR || path.join('/home/z/my-project/.msdata');
  fs.mkdirSync(dataDir, { recursive: true });

  const ses = session.fromPartition('persist:ms');
  ses.setPermissionRequestHandler((wc, permission, cb) => {
    cb(false); // default-deny with a visible toast (see broadcastToast)
  });

  const settingsStore = new Settings(path.join(dataDir, 'settings.json'));
  const history = new History(path.join(dataDir, 'history.json'));
  const bookmarks = new Bookmarks(path.join(dataDir, 'bookmarks.json'));
  const runtime = initRuntime(); // crash reports local-only; update feed off unless configured
  const netaccel = new NetAccelerator(ses);
  netaccel.install();
  netaccel.setEnabled(settingsStore.get().lite);
  netaccel.onNotify = on => broadcastToast(on ? 'Lite Mode on — trackers blocked, lite search, lazy media' : 'Lite Mode off');

  // ------------------------- internal pages protocol ------------------------
  // Registered on the PERSIST session (ses.protocol) — tabs live on that
  // session, so the scheme handler must exist there, not on the default one.
  const PAGE_DIR = path.join(__dirname, '..', 'renderer', 'pages');
  const FIXTURE_DIR = path.join(__dirname, '..', '..', 'tests', 'fixtures');
  const MIME = { '.html': 'text/html', '.css': 'text/css', '.js': 'text/javascript', '.json': 'application/json', '.svg': 'image/svg+xml' };
  ses.protocol.handle('blackbox', async (req) => {
    try {
      const u = new URL(req.url);
      if (u.hostname === 'api') {
        return handleApi(u, req);
      }
      if (u.hostname === 'error') {
        const q = u.searchParams;
        return new Response(errorPageHtml(q.get('code'), q.get('desc'), q.get('u')), { headers: { 'content-type': 'text/html' } });
      }
      if (u.hostname === 'fixture') {
        // Test-only host: benchmark fixtures load through our own protocol so
        // sandboxed tabs can navigate to them and webRequest still sees the
        // https subresources (that is the whole point of the Lite benchmark).
        if (!IS_TEST) return new Response('fixture host is test-only', { status: 404 });
        const rel = u.pathname.replace(/^\/+/, '') || 'index.html';
        if (rel.includes('..') || !/^[\w./-]+$/.test(rel)) return new Response('bad path', { status: 400 });
        const p = path.join(FIXTURE_DIR, rel);
        if (!fs.existsSync(p)) return new Response('not found', { status: 404 });
        return new Response(fs.readFileSync(p), { headers: { 'content-type': MIME[path.extname(p)] || 'application/octet-stream' } });
      }
      const map = { newtab: 'newtab.html', history: 'history.html', bookmarks: 'bookmarks.html' };
      const page = map[u.hostname];
      if (!page) return new Response('not found', { status: 404 });
      // path-aware: '/page.css' on a page host serves the shared stylesheet
      const rel = u.pathname.replace(/^\/+/, '');
      const file = rel ? rel : page;
      if (!/^[\w.-]+$/.test(file)) return new Response('bad path', { status: 400 });
      const p = path.join(PAGE_DIR, file);
      if (!fs.existsSync(p)) return new Response('not found', { status: 404 });
      return new Response(fs.readFileSync(p), { headers: { 'content-type': MIME[path.extname(file)] } });
    } catch (e) {
      return new Response('internal error: ' + e.message, { status: 500 });
    }
  });

  async function handleApi(u, req) {
    const json = obj => new Response(JSON.stringify(obj), { headers: { 'content-type': 'application/json' } });
    switch (u.pathname.replace(/^\//, '')) {
      case 'settings': return json(settingsStore.get());
      case 'tokens': {
        const q = u.searchParams;
        const r = themes.resolve(q.get('theme') || settingsStore.get().theme, q.get('glass') || settingsStore.get().glass, glassCap());
        return new Response(themes.cssText(r), { headers: { 'content-type': 'text/css' } });
      }
      case 'engines': return json(Object.entries(engines.ENGINES).map(([id, e]) => ({ id, name: e.name })));
      case 'history': {
        const limit = Math.min(parseInt(u.searchParams.get('limit') || '20', 10) || 20, 200);
        const q = u.searchParams.get('q');
        return json(q ? history.search(q, limit) : history.recent(limit));
      }
      case 'bookmarks': return json(bookmarks.all());
      case 'theme-chips': {
        const map = {};
        for (const id of themes.THEME_IDS) {
          const t = themes.THEMES[id];
          map[id] = { background: t.background, accent: t.accent, accentSecondary: t.accentSecondary };
        }
        return json(map);
      }
      case 'history-clear': {
        if (req.method === 'POST') { history.clear(); return json({ ok: true }); }
        return json({ ok: false });
      }
      case 'bookmarks-remove': {
        if (req.method === 'POST') {
          try { const b = JSON.parse(await req.text()); bookmarks.remove(b.url); return json({ ok: true }); }
          catch { return json({ ok: false }); }
        }
        return json({ ok: false });
      }
      default: return json({ ok: false, error: 'unknown api' });
    }
  }

  // ----------------------------- window + views -----------------------------
  const win = new BaseWindow({
    width: 1440, height: 900, minWidth: 980, minHeight: 620,
    frame: false, show: false, title: 'Blackbox',
    backgroundColor: '#12151D',
  });

  const chromeView = new WebContentsView({
    webPreferences: {
      preload: path.join(__dirname, '..', 'preload', 'chrome-preload.js'),
      contextIsolation: true, nodeIntegration: false, sandbox: true, spellcheck: false,
    },
  });
  chromeView.setBackgroundColor('#00000000');
  win.contentView.addChildView(chromeView, 0);

  const tabManager = new TabManager({ contentView: win.contentView, chromeView });

  function layout() {
    const [w, h] = win.getContentSize();
    chromeView.setBounds({ x: 0, y: 0, width: w, height: HEADER_H });
    tabManager.bounds(w, h); // full-height tabs => glass blends over page
    try { win.contentView.addChildView(chromeView); } catch (e) {} // chrome stays topmost
  }
  win.on('resize', layout);
  win.once('ready-to-show', () => { win.show(); layout(); });
  // In software-compositing containers `ready-to-show` may never fire —
  // the show must not depend on the compositor (glass degrade contract).
  setTimeout(() => {
    console.log('[show-fallback] visible=', win.isVisible(), 'minimized=', win.isMinimized());
    try {
      if (!win.isVisible()) { win.show(); console.log('[show-fallback] after show visible=', win.isVisible()); }
    } catch (e) { console.log('[show-fallback] ERR', e.message); }
    layout();
  }, 800);
  layout();

  // The chrome page is UI-only — it must never navigate itself away.
  chromeView.webContents.on('will-navigate', e => e.preventDefault());
  chromeView.webContents.loadFile(path.join(__dirname, '..', 'renderer', 'chrome', 'index.html'));

  // --------------------------- theme pipeline -------------------------------
  function glassCap() {
    const env = (process.env.BLACKBOX_GLASS_CAP || 'full').toLowerCase();
    return ['full', 'basic', 'none'].includes(env) ? env : 'full';
  }
  let lastTokens = '';
  function applyTheme() {
    const s = settingsStore.get();
    const r = themes.resolve(s.theme, s.glass, glassCap());
    lastTokens = themes.cssText(r);
    chromeView.webContents.send('ms:tokens', lastTokens);
    // Internal pages (blackbox://) have no preload bridge — push fresh tokens
    // into them directly so theme changes apply live, like the chrome view.
    for (const t of tabManager.tabs.values()) {
      if (/^blackbox:\/\//i.test(t.url)) {
        try {
          t.view.webContents.executeJavaScript(
            `fetch('blackbox://api/tokens').then(r => r.text()).then(css => { document.getElementById('blackbox-tokens').textContent = css; }).catch(() => {})`
          ).catch(() => {});
        } catch (e) {}
      }
    }
    try {
      const active = tabManager.active();
      const solid = themes.THEMES[r.themeId].background;
      if (active) active.view.setBackgroundColor(solid);
    } catch (e) {}
    broadcastState();
  }

  // ------------------------------ downloads ---------------------------------
  const downloads = [];
  let dlId = 1;
  function uniqueSavePath(dir, name) {
    const ext = path.extname(name), base = path.basename(name, ext);
    let p = path.join(dir, name), i = 1;
    while (fs.existsSync(p)) p = path.join(dir, `${base} (${i++})${ext}`);
    return p;
  }
  ses.on('will-download', (e, item) => {
    const savePath = uniqueSavePath(app.getPath('downloads'), item.getFilename());
    item.setSavePath(savePath);
    const d = { id: dlId++, filename: path.basename(savePath), path: savePath, received: 0, total: item.getTotalBytes(), state: 'progressing', ts: Date.now() };
    downloads.unshift(d);
    if (downloads.length > 30) downloads.pop();
    item.on('updated', (e2, aggressive) => {
      d.received = item.getReceivedBytes(); d.total = item.getTotalBytes(); d.state = 'progressing';
      broadcast({ type: 'downloads' });
    });
    item.once('done', (e2, state) => {
      d.received = d.total; d.state = state === 'completed' ? 'done' : state;
      broadcast({ type: 'downloads' });
      broadcastToast(state === 'completed' ? `Downloaded ${d.filename}` : `Download failed: ${d.filename}`);
    });
    broadcast({ type: 'downloads' });
  });

  // ------------------------------ broadcasting ------------------------------
  function broadcast(payload) {
    try { chromeView.webContents.send('ms:event', payload); } catch (e) {}
  }
  function broadcastState() {
    broadcast({ type: 'state', tabs: tabManager.snapshot(), settings: settingsStore.get(), downloads });
  }
  function broadcastToast(text) { broadcast({ type: 'toast', text }); }

  tabManager.on('change', () => broadcastState());
  tabManager.on('tab-event', ev => {
    const tab = tabManager.tabs.get(ev.tabId);
    switch (ev.type) {
      case 'url': {
        broadcast({ type: 'omnibox-url', tabId: ev.tabId, url: ev.data });
        const u = ev.data;
        if (/^https?:/i.test(u)) history.add({ url: u, title: tab ? tab.title : u, ts: Date.now() });
        break;
      }
      case 'title':
        if (tab && /^https?:/i.test(tab.url)) history.retitle(tab.url, ev.data);
        broadcast({ type: 'tab-title', tabId: ev.tabId, title: ev.data });
        break;
      case 'error': {
        const q = `code=${encodeURIComponent(ev.data.code)}&desc=${encodeURIComponent(ev.data.desc || 'network error')}&u=${encodeURIComponent(ev.data.url || '')}`;
        try { tab.view.webContents.loadURL('blackbox://error?' + q); } catch (e) {}
        break;
      }
      case 'crashed': {
        const q = `code=-1000&desc=${encodeURIComponent('The page process crashed (' + (ev.data && ev.data.reason) + ')')}&u=${encodeURIComponent(tab ? tab.url : '')}`;
        try { tab.view.webContents.loadURL('blackbox://error?' + q); } catch (e) {}
        break;
      }
      case 'context-menu': broadcast({ type: 'context-menu', tabId: ev.tabId, params: { x: ev.data.x, y: ev.data.y, linkURL: ev.data.linkURL, srcURL: ev.data.srcURL, mediaType: ev.data.mediaType } }); break;
    }
  });

  // Error pages are real protocol pages: blackbox://error?code=&desc=&u=
  function errorPageHtml(code, desc, url) {
    const r = themes.resolve(settingsStore.get().theme, 'opaque', 'full');
    const t = themes.THEMES[r.themeId];
    const safeUrl = String(url || '').slice(0, 300);
    return `<!doctype html><html><head><meta charset="utf-8"><title>Can't reach this site</title></head>
<body style="margin:0;height:100vh;display:flex;align-items:center;justify-content:center;font-family:system-ui,sans-serif;background:${t.background};color:${t.textPrimary}">
<div style="max-width:520px;padding:40px;border:1px solid ${t.divider};border-radius:16px;background:${t.surface}">
<div style="width:44px;height:44px;border-radius:14px;display:flex;align-items:center;justify-content:center;margin-bottom:14px;background:color-mix(in srgb, ${t.warning} 18%, transparent);color:${t.warning};font-size:22px;font-weight:700">!</div>
<h1 style="font-size:19px;margin:0 0 6px;font-weight:600">Can't reach this site</h1>
<p style="font-size:13px;color:${t.textSecondary};margin:0 0 4px;word-break:break-all">${safeUrl}</p>
<p style="font-size:12px;color:${t.textSecondary};margin:0 0 20px">Error ${code} — ${String(desc || 'network error').replace(/[<>]/g, '')}</p>
<div style="display:flex;gap:10px">
<a href="${safeUrl}" style="padding:9px 18px;border-radius:10px;background:${t.accent};color:${t.textPrimary};text-decoration:none;font-size:13px;font-weight:600">Try again</a>
<a href="blackbox://newtab" style="padding:9px 18px;border-radius:10px;border:1px solid ${t.divider};color:${t.textSecondary};text-decoration:none;font-size:13px">New tab</a>
</div></div></body></html>`;
  }

  // -------------------------------- IPC -------------------------------------
  ipcMain.handle('ms:get-state', () => ({
    tabs: tabManager.snapshot(), settings: settingsStore.get(), downloads,
    themes: themes.THEME_IDS.map(id => ({ id, name: themes.THEMES[id].name, dark: themes.THEMES[id].dark })),
    glassLevels: themes.GLASS_LEVELS, engines: Object.entries(engines.ENGINES).map(([id, e]) => ({ id, name: e.name })),
    maximized: win.isMaximized(),
    runtime: runtime.info(),
  }));
  ipcMain.handle('ms:tab-new', (e, url) => { tabManager.createTab(url || 'blackbox://newtab'); });
  ipcMain.handle('ms:tab-close', (e, id) => tabManager.close(id));
  ipcMain.handle('ms:tab-activate', (e, id) => tabManager.activate(id));
  ipcMain.handle('ms:navigate', (e, { id, url }) => tabManager.navigate(id, url));
  ipcMain.handle('ms:nav', (e, { id, dir }) => tabManager.nav(id, dir));
  ipcMain.handle('ms:reload', (e, id) => tabManager.reload(id));
  ipcMain.handle('ms:stop', (e, id) => tabManager.stop(id));
  ipcMain.handle('ms:zoom', (e, { id, delta }) => tabManager.zoom(id, delta));
  ipcMain.handle('ms:omnibox-suggest', (e, q) => {
    const out = [];
    const s = settingsStore.get();
    for (const b of bookmarks.all()) if ((b.title + b.url).toLowerCase().includes(q.toLowerCase())) out.push({ kind: 'bookmark', title: b.title, url: b.url });
    for (const h of history.search(q, 5)) out.push({ kind: 'history', title: h.title, url: h.url });
    out.push({ kind: 'search', title: q, url: engines.resolveInput(q, s.engine, s.lite) });
    return out.slice(0, 7);
  });
  ipcMain.handle('ms:settings-set', (e, patch) => {
    settingsStore.set(patch);
    applyTheme();
    if ('lite' in patch) netaccel.setEnabled(settingsStore.get().lite);
    if ('reducedMotion' in patch) broadcast({ type: 'settings', settings: settingsStore.get() });
    return settingsStore.get();
  });
  ipcMain.handle('ms:bookmark-toggle', (e, { url, title }) => {
    if (bookmarks.has(url)) bookmarks.remove(url); else bookmarks.add({ url, title });
    broadcastState();
    return bookmarks.has(url);
  });
  ipcMain.handle('ms:bookmark-is', (e, url) => bookmarks.has(url));
  ipcMain.handle('ms:downloads-open', (e, p) => { if (p && fs.existsSync(p)) shell.showItemInFolder(p); });
  ipcMain.handle('ms:open-external', (e, url) => { if (/^https?:\/\//i.test(url)) shell.openExternal(url); });
  ipcMain.handle('ms:window', (e, action) => {
    if (action === 'minimize') win.minimize();
    if (action === 'maximize') win.isMaximized() ? win.unmaximize() : win.maximize();
    if (action === 'close') win.close();
    broadcast({ type: 'window', maximized: win.isMaximized() });
  });
  ipcMain.handle('ms:devtools', (e, id) => {
    const tab = tabManager.tabs.get(id || tabManager.activeId);
    if (tab) tab.view.webContents.openDevTools({ mode: 'detach' });
  });
  ipcMain.handle('ms:updates-check', () => runtime.checkForUpdates());

  // Global page-side shortcuts (Ctrl+L etc.) relayed from tab webContents.
  tabManager.on('tab-event', () => {});
  ses.on('created', () => {});

  // Wire lite-mode lazy-media injection into every tab creation (before the
  // first tab exists, so every tab is covered).
  const origCreate = tabManager.createTab.bind(tabManager);
  tabManager.createTab = (url, activate) => {
    const t = origCreate(url, activate);
    netaccel.attachToTab(t);
    return t;
  };

  // first tab
  const first = tabManager.createTab(settingsStore.get().homepage || 'blackbox://newtab');
  applyTheme();
  try { first.view.setBackgroundColor(themes.THEMES[settingsStore.get().theme].background); } catch (e) {}

  netaccel.attachTabHook = null;

  // Test harness (real measurements — see tests/harness.js)
  if (IS_TEST) {
    require(path.join(__dirname, '..', '..', 'tests', 'harness')).run({
      win, chromeView, tabManager, settingsStore, history, bookmarks, netaccel, ses, app,
      applyTheme, dataDir,
    }).catch(err => {
      console.error('HARNESS-FAIL', err);
      app.exit(1);
    });
  }

  win.on('closed', () => { tabManager.destroyAll(); });
});

app.on('window-all-closed', () => app.quit());
