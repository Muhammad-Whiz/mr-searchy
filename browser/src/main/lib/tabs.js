'use strict';
// ---------------------------------------------------------------------------
// Tab lifecycle controller — sandbox-track port of
// chromium_integration/blackbox/browser/blackbox_tab_lifecycle.cc semantics:
// every tab is a real WebContentsView on the shared persisted session,
// hard protections on lifecycle edges, deterministic activation order.
// ---------------------------------------------------------------------------
const { WebContentsView } = require('electron');
const { EventEmitter } = require('events');

let NEXT_ID = 1;

class TabManager extends EventEmitter {
  constructor(opts) {
    super();
    this.contentView = opts.contentView;
    this.partition = opts.partition || 'persist:ms';
    this.tabs = new Map();      // id -> tab record
    this.order = [];            // activation/recency order, most recent last
    this.activeId = null;
    this.chromeView = opts.chromeView; // kept above tab views by main.js layout
  }

  snapshot() {
    return this.order.slice().reverse().map(id => {
      const t = this.tabs.get(id);
      let canBack = false, canForward = false;
      try {
        const nh = t.view.webContents.navigationHistory;
        canBack = nh.canGoBack(); canForward = nh.canGoForward();
      } catch (e) { /* destroyed tab */ }
      return {
        id: t.id, title: t.title, url: t.url, favicon: t.favicon,
        loading: t.loading, canBack, canForward, active: id === this.activeId,
      };
    });
  }

  emitChange() { this.emit('change', this.snapshot()); }
  emitTab(type, tab, data) { this.emit('tab-event', { type, tabId: tab.id, data: data === undefined ? null : data }); }

  createTab(url, activate = true) {
    const dbgCreate = (...a) => { if (process.env.BB_TEST_PLAN) console.log('[tab-dbg]', 'create', ...a); };
    const view = new WebContentsView({
      webPreferences: {
        partition: this.partition,
        contextIsolation: true,
        nodeIntegration: false,
        sandbox: true,
        spellcheck: false,
      },
    });
    const tab = { id: NEXT_ID++, view, title: 'New tab', url: url || 'blackbox://newtab', favicon: null, loading: false };
    this.tabs.set(tab.id, tab);
    this.wire(tab);
    this.order.push(tab.id);
    if (this._lastBounds) { try { view.setBounds(this._lastBounds); } catch (e) {} }
    if (activate) {
      this.activate(tab.id, { skipCreate: true });
    } else {
      this.contentView.addChildView(view, 0); // background tab: bottom of the stack
    }
    this.emitChange();
    view.webContents.loadURL(tab.url).catch(e => dbgCreate('loadURL-reject', e.message));
    return tab;
  }

  wire(tab) {
    const wc = tab.view.webContents;
    const dbg = (...a) => { if (process.env.BB_TEST_PLAN) console.log('[tab-dbg]', tab.id, ...a); };

    // Views swapped in after the first activation must keep producing frames
    // (background throttling suspends rAF for offscreen-heuristic tabs under
    // software compositing — pages would load but never paint).
    try { wc.setBackgroundThrottling(false); } catch (e) {}
    wc.on('did-start-loading', () => dbg('start-loading'));
    wc.on('dom-ready', () => dbg('dom-ready'));
    wc.on('did-finish-load', () => dbg('finish-load'));
    wc.on('did-stop-loading', () => dbg('stop-loading'));
    wc.on('unresponsive', () => dbg('unresponsive'));
    wc.on('did-fail-provisional-load', (e, code, desc, url) => dbg('fail-provisional', code, desc, url));
    wc.on('console-message', (e, level, msg) => dbg('console', level, msg));
    wc.on('render-process-gone', (e, d) => dbg('proc-gone', d.reason));

    wc.setWindowOpenHandler(({ url, disposition }) => {
      if (/^https?:\/\//i.test(url) || /^blackbox:\/\//i.test(url)) {
        this.createTab(url, disposition !== 'background-tab');
      }
      return { action: 'deny' };
    });

    wc.on('did-start-loading', () => { tab.loading = true; this.emitTab('loading', tab, true); this.emitChange(); });
    wc.on('did-stop-loading', () => { tab.loading = false; this.emitTab('loading', tab, false); this.emitChange(); });

    wc.on('did-navigate', (e, url) => {
      tab.url = url; tab.favicon = null;
      this.emitTab('url', tab, url);
      this.emitChange();
    });
    wc.on('did-navigate-in-page', (e, url, isMain) => {
      if (isMain) { tab.url = url; this.emitTab('url', tab, url); this.emitChange(); }
    });
    wc.on('page-title-updated', (e, title) => {
      tab.title = title || 'Untitled';
      this.emitTab('title', tab, tab.title);
      this.emitChange();
    });
    wc.on('page-favicon-updated', (e, icons) => {
      const u = Array.isArray(icons) && icons.length ? icons[icons.length - 1] : null;
      if (u && /^https?:/i.test(u)) { tab.favicon = u; this.emitTab('favicon', tab, u); }
    });

    wc.on('did-fail-load', (e, code, desc, url, isMain) => {
      if (!isMain || code === -3) return; // -3 = aborted (user navigation), not an error page
      this.emitTab('error', tab, { code, desc, url });
    });
    wc.on('render-process-gone', (e, details) => {
      this.emitTab('crashed', tab, { reason: details.reason });
    });
    wc.on('found-in-page', () => {});
    wc.on('context-menu', (e, params) => this.emitTab('context-menu', tab, params));
  }

  activate(id, opts = {}) {
    if (!this.tabs.has(id)) return;
    const prev = this.activeId;
    this.activeId = id;
    // Recency order for deterministic close-neighbour behavior.
    this.order = this.order.filter(x => x !== id); this.order.push(id);
    const tab = this.tabs.get(id);
    // Attach the active tab on TOP of the stack (if not already attached),
    // then drop the previously active view, then force the chrome header back
    // on top. Attach order matters: some compositors never produce frames for
    // views that are attached below an already-composited sibling.
    try {
      if (!this.contentView.children.includes(tab.view)) {
        this.contentView.addChildView(tab.view);
      }
    } catch (e) {}
    if (prev && prev !== id && this.tabs.has(prev)) {
      try { this.contentView.removeChildView(this.tabs.get(prev).view); } catch (e) {}
    }
    try {
      this.contentView.removeChildView(this.chromeView);
      this.contentView.addChildView(this.chromeView); // chrome stays topmost
    } catch (e) {}
    if (!opts.skipCreate) { try { tab.view.webContents.focus(); } catch (e) {} }
    // Force the compositor to produce a frame for the swapped-in view.
    try { tab.view.webContents.invalidate(); } catch (e) {}
    this.emitTab('activated', tab, null);
    this.emitChange();
  }

  close(id) {
    const tab = this.tabs.get(id);
    if (!tab) return;
    const idx = this.order.indexOf(id);
    try { this.contentView.removeChildView(tab.view); } catch (e) {}
    try { tab.view.webContents.close(); } catch (e) {}
    this.tabs.delete(id);
    this.order = this.order.filter(x => x !== id);
    if (this.activeId === id) {
      this.activeId = null;
      // Activate the right-hand neighbour, else left-hand, else a fresh NTP.
      const next = this.order[Math.min(idx, this.order.length - 1)];
      if (next) this.activate(next);
      else this.createTab('blackbox://newtab');
    }
    this.emitChange();
  }

  active() { return this.activeId != null ? this.tabs.get(this.activeId) : null; }

  navigate(id, url) {
    const tab = this.tabs.get(id);
    if (!tab || !url) return;
    tab.url = url;
    try { tab.view.webContents.loadURL(url); } catch (e) {}
    try { tab.view.webContents.focus(); } catch (e) {}
    this.emitChange();
  }

  nav(id, dir) {
    const tab = this.tabs.get(id); if (!tab) return;
    try {
      const nh = tab.view.webContents.navigationHistory;
      if (dir === 'back' && nh.canGoBack()) nh.goBack();
      if (dir === 'forward' && nh.canGoForward()) nh.goForward();
    } catch (e) {}
  }
  reload(id) { const t = this.tabs.get(id); if (t) try { t.view.webContents.reload(); } catch (e) {} }
  stop(id) { const t = this.tabs.get(id); if (t) try { t.view.webContents.stop(); } catch (e) {} }
  zoom(id, delta) {
    const t = this.tabs.get(id); if (!t) return;
    try { const wc = t.view.webContents; wc.setZoomLevel(delta === 0 ? 0 : wc.getZoomLevel() + delta); } catch (e) {}
  }

  bounds(w, h) {
    this._lastBounds = { x: 0, y: 0, width: w, height: h };
    for (const t of this.tabs.values()) {
      try { t.view.setBounds(this._lastBounds); } catch (e) {}
    }
  }

  destroyAll() {
    for (const t of this.tabs.values()) { try { t.view.webContents.close(); } catch (e) {} }
    this.tabs.clear(); this.order = []; this.activeId = null;
  }
}

module.exports = { TabManager };
