'use strict';
// Blackbox chrome UI renderer. State comes from main; this file renders
// and dispatches — no business logic lives here.

const $ = s => document.querySelector(s);

const state = {
  tabs: [], activeId: null, settings: {}, downloads: [],
  themes: [], glassLevels: [], engines: [], maximized: false,
  bookmarksUrl: false, runtime: { version: '1.0.0', chrome: '' },
};
let menuOpen = null; // 'menu' | 'theme' | 'downloads' | 'ctx'

// ------------------------------------------------------------------ tokens
window.ms.onTokens(css => { $('#blackbox-tokens') ? applyCss(css) : null; });
function applyCss(css) { document.getElementById('blackbox-tokens').textContent = css; }

// ------------------------------------------------------------------ events
window.ms.onEvent(async ev => {
  switch (ev.type) {
    case 'state': mergeState(ev); break;
    case 'tokens': applyCss(ev.css); break;
    case 'omnibox-url': if (ev.tabId === state.activeId) setOmniboxFromUrl(ev.url); break;
    case 'tab-title': if (ev.tabId === state.activeId) updateStar(ev.tabId); break;
    case 'downloads': refreshState(); break;
    case 'toast': toast(ev.text); break;
    case 'window': state.maximized = ev.maximized; break;
    case 'focus-omnibox': focusOmnibox(); break;
    case 'context-menu': showCtxMenu(ev); break;
    case 'settings': state.settings = ev.settings; break;
  }
});

async function refreshState() {
  const s = await window.ms.getState();
  state.tabs = s.tabs; state.settings = s.settings; state.downloads = s.downloads;
  state.activeId = (s.tabs.find(t => t.active) || {}).id || null;
  renderNav();
  if (menuOpen === 'downloads') renderDownloadsPanel();
}

function mergeState(ev) {
  const prevActive = state.activeId;
  state.tabs = ev.tabs; state.settings = ev.settings;
  state.downloads = ev.downloads;
  state.activeId = (ev.tabs.find(t => t.active) || {}).id || null;
  renderTabs();
  renderNav();
  if (prevActive !== state.activeId) {
    const t = state.tabs.find(x => x.id === state.activeId);
    if (t && document.activeElement !== $('#omnibox-input')) setOmniboxFromUrl(t.url);
    updateStar(state.activeId);
  }
  if (menuOpen === 'downloads') renderDownloadsPanel();
}

// ------------------------------------------------------------------- tabs
function renderTabs() {
  const strip = $('#tabstrip');
  strip.textContent = '';
  for (const t of state.tabs) {
    const el = document.createElement('div');
    el.className = 'tab' + (t.active ? ' active' : '');
    el.setAttribute('role', 'tab');
    el.setAttribute('aria-selected', t.active ? 'true' : 'false');
    el.tabIndex = 0;
    el.title = t.title + '\n' + t.url;

    const fav = document.createElement('span');
    fav.className = 'fav';
    if (t.loading) {
      const sp = document.createElement('div'); sp.className = 'spinner'; fav.appendChild(sp);
    } else if (t.favicon) {
      const img = document.createElement('img'); img.src = t.favicon; img.onerror = () => { img.remove(); fav.textContent = initial(t); };
      fav.appendChild(img);
    } else fav.textContent = initial(t);
    el.appendChild(fav);

    const ttl = document.createElement('span');
    ttl.className = 'ttl';
    ttl.textContent = t.title || 'New tab';
    el.appendChild(ttl);

    const close = document.createElement('button');
    close.className = 'close'; close.title = 'Close tab (Ctrl+W)'; close.setAttribute('aria-label', 'Close tab: ' + t.title);
    close.innerHTML = '<svg viewBox="0 0 16 16" width="10" height="10"><path d="M3.5 3.5l9 9M12.5 3.5l-9 9" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg>';
    close.addEventListener('click', e => { e.stopPropagation(); window.ms.closeTab(t.id); });
    el.appendChild(close);

    el.addEventListener('mousedown', e => { if (e.button === 1) { e.preventDefault(); window.ms.closeTab(t.id); } else window.ms.activate(t.id); });
    el.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); window.ms.activate(t.id); } });
    strip.appendChild(el);
  }
}
const initial = t => (t.title || 'N').trim().charAt(0).toUpperCase();

// ------------------------------------------------------------- nav + omnibox
function renderNav() {
  const t = state.tabs.find(x => x.id === state.activeId);
  $('#nav-back').disabled = !(t && t.canBack);
  $('#nav-forward').disabled = !(t && t.canForward);
  const loading = t && t.loading;
  $('#ic-reload').hidden = !!loading;
  $('#ic-stop').hidden = !loading;
  $('#progress').hidden = !loading;
  const badge = $('#dl-badge');
  const active = state.downloads.filter(d => d.state === 'progressing').length;
  badge.hidden = active === 0;
  badge.textContent = active;
}

function setOmniboxFromUrl(url) {
  const input = $('#omnibox-input');
  if (document.activeElement === input) return;
  input.value = url.startsWith('blackbox://') ? '' : url;
  const lock = $('#ic-lock'), search = $('#ic-search'), icon = $('#scheme-icon');
  if (/^https:\/\//i.test(url)) { icon.className = 'secure'; lock.hidden = false; search.hidden = true; }
  else if (/^http:\/\//i.test(url)) { icon.className = 'insecure'; lock.hidden = false; search.hidden = true; }
  else { icon.className = ''; lock.hidden = true; search.hidden = false; }
}

function focusOmnibox() {
  const input = $('#omnibox-input');
  input.focus(); input.select();
}

async function omniboxSubmit(raw) {
  const t = state.tabs.find(x => x.id === state.activeId);
  if (!t) return;
  const url = await resolveToUrl(raw);
  if (url) window.ms.navigate(t.id, url);
}

// Client-side mirror of the resolver for the suggestion preview; the real
// resolution still happens in main (blackbox_omnibox_resolver policy).
async function resolveToUrl(raw) {
  const s = state.settings;
  const q = raw.trim();
  if (!q) return null;
  if (/^blackbox:\/\//i.test(q) || /^https?:\/\//i.test(q)) return q;
  if (/^[a-z0-9][a-z0-9.-]*\.[a-z]{2,}(:\d+)?([/?#].*)?$/i.test(q) || /^localhost(:\d+)?/i.test(q)) return 'https://' + q;
  const eng = (state.engines.find(e => e.id === s.engine) || { name: 'DuckDuckGo' }).name;
  return eng; // fallback: main resolves search
}

let suggTimer = null;
$('#omnibox-input').addEventListener('input', e => {
  clearTimeout(suggTimer);
  const q = e.target.value.trim();
  if (!q) { hideSuggestions(); return; }
  suggTimer = setTimeout(async () => {
    const sugg = await window.ms.suggest(q);
    renderSuggestions(q, sugg);
  }, 120);
});
$('#omnibox-input').addEventListener('focus', () => { const t = state.tabs.find(x => x.id === state.activeId); if (t) { $('#omnibox-input').select(); } });
$('#omnibox-input').addEventListener('blur', () => setTimeout(hideSuggestions, 150));
$('#omnibox-input').addEventListener('keydown', e => {
  const list = [...$('#suggestions').children];
  const selIdx = list.findIndex(x => x.classList.contains('sel'));
  if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
    e.preventDefault();
    const next = e.key === 'ArrowDown' ? Math.min(selIdx + 1, list.length - 1) : Math.max(selIdx - 1, 0);
    list.forEach((x, i) => { x.classList.toggle('sel', i === next); x.setAttribute('aria-selected', i === next ? 'true' : 'false'); });
  } else if (e.key === 'Enter') {
    e.preventDefault();
    const sel = list[selIdx];
    const url = sel ? sel.dataset.url : null;
    hideSuggestions();
    const t = state.tabs.find(x => x.id === state.activeId);
    if (t && url) window.ms.navigate(t.id, url);
    else omniboxSubmit(e.target.value);
  } else if (e.key === 'Escape') { hideSuggestions(); e.target.blur(); }
});

function renderSuggestions(q, sugg) {
  const box = $('#suggestions');
  box.textContent = '';
  if (!sugg || !sugg.length) { hideSuggestions(); return; }
  for (const s of sugg) {
    const row = document.createElement('div');
    row.className = 'sugg'; row.dataset.url = s.url || '';
    row.setAttribute('role', 'option'); row.setAttribute('aria-selected', 'false');
    const k = document.createElement('span');
    k.className = 'k' + (s.kind === 'search' ? ' search' : '');
    k.textContent = s.kind === 'search' ? 'S' : s.kind === 'bookmark' ? 'B' : 'H';
    const txt = document.createElement('div'); txt.className = 'txt';
    const t1 = document.createElement('div'); t1.className = 't1'; t1.textContent = s.title;
    const t2 = document.createElement('div'); t2.className = 't2'; t2.textContent = s.url;
    txt.append(t1, t2);
    row.append(k, txt);
    row.addEventListener('mousedown', e => { e.preventDefault(); hideSuggestions(); window.ms.navigate(state.activeId, s.url); });
    box.appendChild(row);
  }
  box.hidden = false;
}
function hideSuggestions() { $('#suggestions').hidden = true; $('#suggestions').textContent = ''; }

// ------------------------------------------------------------- star
async function updateStar(tabId) {
  const t = state.tabs.find(x => x.id === tabId);
  if (!t || !/^https?:/i.test(t.url)) { $('#star').classList.remove('starred'); return; }
  const has = await window.ms.isBookmarked(t.url);
  $('#star').classList.toggle('starred', has);
}
$('#star').addEventListener('click', async () => {
  const t = state.tabs.find(x => x.id === state.activeId);
  if (!t || !/^https?:/i.test(t.url)) { toast('Bookmarks work on web pages'); return; }
  const now = await window.ms.toggleBookmark(t.url, t.title);
  $('#star').classList.toggle('starred', now);
  toast(now ? 'Bookmarked' : 'Bookmark removed');
});

// ------------------------------------------------------------- panels
function closePanels(except) {
  for (const id of ['menu', 'theme-panel', 'downloads-panel']) {
    if (id !== except) { $('#' + id).hidden = true; }
  }
  if (!except) menuOpen = null;
}

$('#btn-menu').addEventListener('click', () => {
  if (menuOpen === 'menu') return closePanels();
  closePanels('menu'); menuOpen = 'menu'; renderMenu();
});
$('#btn-downloads').addEventListener('click', () => {
  if (menuOpen === 'downloads') return closePanels();
  closePanels('downloads'); menuOpen = 'downloads'; renderDownloadsPanel();
});
document.addEventListener('mousedown', e => {
  if (!e.target.closest('.panel') && !e.target.closest('#btn-menu') && !e.target.closest('#btn-downloads')) closePanels();
});

function menuItem(icon, label, onclick, opts = {}) {
  const b = document.createElement('button');
  b.className = 'p-item';
  if (icon) b.innerHTML = icon;
  const l = document.createElement('span'); l.className = 'grow'; l.textContent = label;
  b.appendChild(l);
  if (opts.kbd) { const k = document.createElement('span'); k.className = 'kbd'; k.textContent = opts.kbd; b.appendChild(k); }
  if (opts.toggle != null) { const t = document.createElement('span'); t.className = 'tgl' + (opts.toggle ? ' on' : ''); b.appendChild(t); }
  b.addEventListener('click', onclick);
  return b;
}
function menuLabel(text) { const d = document.createElement('div'); d.className = 'p-label'; d.textContent = text; return d; }
function menuSep() { const d = document.createElement('div'); d.className = 'p-sep'; return d; }

const IC = {
  tab: '<svg viewBox="0 0 16 16"><rect x="2.5" y="3.5" width="11" height="9" rx="2" stroke="currentColor" fill="none" stroke-width="1.4"/><path d="M2.5 6.5h11" stroke="currentColor" stroke-width="1.4"/></svg>',
  hist: '<svg viewBox="0 0 16 16"><circle cx="8" cy="8" r="5.5" stroke="currentColor" fill="none" stroke-width="1.4"/><path d="M8 5v3.2l2.2 1.6" stroke="currentColor" fill="none" stroke-width="1.4" stroke-linecap="round"/></svg>',
  star: '<svg viewBox="0 0 16 16"><path d="M8 2.6l1.55 3.14 3.47.5-2.51 2.45.6 3.46L8 10.5l-3.1 1.64.6-3.45L3 6.24l3.46-.5L8 2.6z" stroke="currentColor" fill="none" stroke-width="1.3" stroke-linejoin="round"/></svg>',
  dl: '<svg viewBox="0 0 16 16"><path d="M8 3v7M5 7.5L8 10.5l3-3M3.5 12.5h9" stroke="currentColor" fill="none" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>',
  bolt: '<svg viewBox="0 0 16 16"><path d="M8.7 2L4 9h3l-.7 5L12 7H9l.7-5z" stroke="currentColor" fill="none" stroke-width="1.3" stroke-linejoin="round"/></svg>',
  palette: '<svg viewBox="0 0 16 16"><circle cx="8" cy="8" r="5.5" stroke="currentColor" fill="none" stroke-width="1.4"/><circle cx="6" cy="6.5" r="1" fill="currentColor"/><circle cx="10" cy="6.5" r="1" fill="currentColor"/><circle cx="8" cy="10" r="1" fill="currentColor"/></svg>',
  motion: '<svg viewBox="0 0 16 16"><path d="M3 8h2l1.5-4 2.5 8L10.5 8H13" stroke="currentColor" fill="none" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>',
  info: '<svg viewBox="0 0 16 16"><circle cx="8" cy="8" r="5.5" stroke="currentColor" fill="none" stroke-width="1.4"/><path d="M8 7.4v3.2M8 5.4v.2" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg>',
  ext: '<svg viewBox="0 0 16 16"><path d="M8.5 2.5h5v5M13.5 2.5L7.5 8.5" stroke="currentColor" fill="none" stroke-width="1.4" stroke-linecap="round"/></svg>',
};

function renderMenu() {
  const m = $('#menu');
  m.textContent = '';
  const s = state.settings;
  m.append(
    menuItem(IC.tab, 'New tab', () => { window.ms.newTab(); closePanels(); }, { kbd: 'Ctrl+T' }),
    menuItem(IC.hist, 'History', () => { window.ms.navigate(state.activeId, 'blackbox://history'); closePanels(); }),
    menuItem(IC.star, 'Bookmarks', () => { window.ms.navigate(state.activeId, 'blackbox://bookmarks'); closePanels(); }),
    menuItem(IC.dl, 'Downloads', () => { closePanels('downloads'); menuOpen = 'downloads'; renderDownloadsPanel(); }),
    menuSep(),
    menuItem(IC.bolt, 'Lite Mode — low data', () => window.ms.setSettings({ lite: !s.lite }), { toggle: s.lite }),
    menuItem(IC.palette, 'Themes & glass', () => { closePanels('theme-panel'); menuOpen = 'theme'; renderThemePanel(); }),
    menuItem(IC.motion, 'Reduce motion', () => window.ms.setSettings({ reducedMotion: !s.reducedMotion }), { toggle: s.reducedMotion }),
    menuSep(),
    menuItem(IC.info, 'About Blackbox', async () => {
      closePanels();
      const r = state.runtime || {};
      const upd = await window.ms.checkUpdates().catch(() => null);
      let updTxt = '';
      if (upd && upd.ok) updTxt = upd.updateAvailable ? ` · update available: ${upd.latest}` : ' · up to date';
      else if (upd && !upd.ok) updTxt = '';
      toast(`Blackbox v${r.version || '?'} — Chromium ${r.chrome || '?'} engine${updTxt}. Crash data: ${r.crashUpload || 'local-only'}.`);
    }),
    menuItem(IC.ext, 'Engine DevTools', () => window.ms.devtools(state.activeId)),
  );
  m.hidden = false;
}

function renderDownloadsPanel() {
  const p = $('#downloads-panel');
  p.textContent = '';
  p.appendChild(menuLabel('Downloads'));
  if (!state.downloads.length) {
    const e = document.createElement('div');
    e.style.cssText = 'padding:16px 10px;font-size:12.5px;color:var(--blackbox-text-2);text-align:center';
    e.textContent = 'No downloads yet';
    p.appendChild(e);
  }
  for (const d of state.downloads.slice(0, 8)) {
    const row = document.createElement('div'); row.className = 'dl-row';
    const top = document.createElement('div'); top.className = 'dl-top';
    const nm = document.createElement('span'); nm.className = 'dl-name'; nm.textContent = d.filename;
    const st = document.createElement('span'); st.className = 'dl-state';
    st.textContent = d.state === 'done' ? pct(d) : d.state === 'progressing' ? pct(d) : d.state;
    top.append(nm, st);
    const bar = document.createElement('div'); bar.className = 'dl-bar';
    const fill = document.createElement('i'); fill.style.width = pct(d); bar.appendChild(fill);
    row.append(top, bar);
    row.addEventListener('click', () => window.ms.openDownload(d.path));
    p.appendChild(row);
  }
  p.hidden = false;
}
const pct = d => Math.min(100, Math.round((d.received / Math.max(d.total || 1, 1)) * 100)) + '%';

function renderThemePanel() {
  const p = $('#theme-panel');
  p.textContent = '';
  p.appendChild(menuLabel('Theme'));
  const grid = document.createElement('div'); grid.className = 'theme-grid';
  for (const t of state.themes) {
    const card = document.createElement('button');
    card.className = 'theme-card' + (state.settings.theme === t.id ? ' sel' : '');
    // chips use the canonical preset colors via the token API (fetch once)
    card.innerHTML = `<div class="chips" data-theme="${t.id}"><i></i><i></i><i></i></div><div class="nm">${t.name}</div>`;
    card.addEventListener('click', () => { window.ms.setSettings({ theme: t.id }).then(() => renderThemePanel()); });
    grid.appendChild(card);
  }
  p.appendChild(grid);
  p.appendChild(menuLabel('Glass level'));
  const seg = document.createElement('div'); seg.className = 'seg';
  for (const g of state.glassLevels) {
    const b = document.createElement('button');
    b.textContent = g === 'subtle' ? 'Subtle' : g === 'clear' ? 'Clear' : 'Opaque';
    if (state.settings.glass === g) b.classList.add('sel');
    b.addEventListener('click', () => window.ms.setSettings({ glass: g }).then(() => renderThemePanel()));
    seg.appendChild(b);
  }
  p.appendChild(seg);
  const note = document.createElement('div');
  note.style.cssText = 'margin-top:10px;font-size:11px;color:var(--blackbox-text-2);line-height:1.5';
  note.textContent = 'Glass degrades mechanically: without a compositor everything falls back to Opaque — the UI never breaks.';
  p.appendChild(note);
  p.hidden = false;
  // paint chips with real preset colors
  fetch('blackbox://api/theme-chips').then(r => r.json()).then(map => {
    p.querySelectorAll('.chips').forEach(el => {
      const t = map[el.dataset.theme]; if (!t) return;
      const [a, b, c] = el.children;
      a.style.background = t.background; b.style.background = t.accent; c.style.background = t.accentSecondary;
    });
  }).catch(() => {});
}

// ------------------------------------------------------------- context menu
function showCtxMenu(ev) {
  closePanels();
  let m = $('#ctx-menu');
  if (!m) { m = document.createElement('div'); m.id = 'ctx-menu'; m.className = 'panel'; document.body.appendChild(m); }
  m.textContent = '';
  const p = ev.params || {};
  if (p.linkURL) m.appendChild(menuItem(IC.ext, 'Open link in new tab', () => window.ms.newTab(p.linkURL)));
  if (p.srcURL && p.mediaType === 'image') m.appendChild(menuItem(IC.ext, 'Open image in new tab', () => window.ms.newTab(p.srcURL)));
  if (p.linkURL) m.appendChild(menuItem(null, 'Copy link address', () => navigator.clipboard.writeText(p.linkURL)));
  m.appendChild(menuItem(IC.tab, 'Back', () => window.ms.nav(state.activeId, 'back')));
  m.appendChild(menuItem(IC.tab, 'Reload', () => window.ms.reload(state.activeId)));
  m.appendChild(menuItem(null, 'Inspect', () => window.ms.devtools(ev.tabId)));
  m.style.left = Math.min(p.x || 20, window.innerWidth - 220) + 'px';
  m.style.top = Math.min(p.y || 20, window.innerHeight - 260) + 'px';
  m.hidden = false;
  menuOpen = 'ctx';
  const closer = e => { if (!e.target.closest('#ctx-menu')) { m.hidden = true; document.removeEventListener('mousedown', closer); } };
  setTimeout(() => document.addEventListener('mousedown', closer), 50);
}

// ------------------------------------------------------------- toast
let toastTimer = null;
function toast(text) {
  const t = $('#toast');
  t.textContent = text; t.hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { t.hidden = true; }, 2600);
}

// ------------------------------------------------------------- controls
$('#win-min').addEventListener('click', () => window.ms.window('minimize'));
$('#win-max').addEventListener('click', () => window.ms.window('maximize'));
$('#win-close').addEventListener('click', () => window.ms.window('close'));
$('#newtab').addEventListener('click', () => window.ms.newTab());
$('#nav-back').addEventListener('click', () => window.ms.nav(state.activeId, 'back'));
$('#nav-forward').addEventListener('click', () => window.ms.nav(state.activeId, 'forward'));
$('#nav-reload').addEventListener('click', () => {
  const t = state.tabs.find(x => x.id === state.activeId);
  t && t.loading ? window.ms.stop(t.id) : window.ms.reload(state.activeId);
});

$('#tabs-row').addEventListener('dblclick', e => {
  if (e.target.closest('.tab') || e.target.closest('button')) return;
  window.ms.window('maximize');
});

// Keyboard shortcuts (chrome side; page-side ones are relayed by main)
document.addEventListener('keydown', e => {
  const ctrl = e.ctrlKey || e.metaKey;
  if (ctrl && e.key === 't') { e.preventDefault(); window.ms.newTab(); }
  else if (ctrl && e.key === 'w') { e.preventDefault(); state.activeId && window.ms.closeTab(state.activeId); }
  else if (ctrl && e.key === 'l') { e.preventDefault(); focusOmnibox(); }
  else if (ctrl && e.key === 'r') { e.preventDefault(); window.ms.reload(state.activeId); }
  else if (ctrl && e.key === 'd') { e.preventDefault(); $('#star').click(); }
  else if (ctrl && (e.key === '=' || e.key === '+')) { e.preventDefault(); window.ms.zoom(state.activeId, 0.5); }
  else if (ctrl && e.key === '-') { e.preventDefault(); window.ms.zoom(state.activeId, -0.5); }
  else if (ctrl && e.key === '0') { e.preventDefault(); window.ms.zoom(state.activeId, 0); }
  else if (ctrl && e.key === 'Tab') {
    e.preventDefault();
    const idx = state.tabs.findIndex(t => t.id === state.activeId);
    const next = state.tabs[(idx + (e.shiftKey ? -1 : 1) + state.tabs.length) % state.tabs.length];
    next && window.ms.activate(next.id);
  }
  else if (e.altKey && e.key === 'ArrowLeft') { e.preventDefault(); window.ms.nav(state.activeId, 'back'); }
  else if (e.altKey && e.key === 'ArrowRight') { e.preventDefault(); window.ms.nav(state.activeId, 'forward'); }
});

// ---------------------------------------------------------------- boot
(async function boot() {
  const s = await window.ms.getState();
  state.tabs = s.tabs; state.settings = s.settings; state.downloads = s.downloads;
  state.themes = s.themes; state.glassLevels = s.glassLevels; state.engines = s.engines;
  state.activeId = (s.tabs.find(t => t.active) || {}).id || null;
  state.maximized = s.maximized;
  state.runtime = s.runtime || state.runtime;
  if (state.settings.reducedMotion) document.documentElement.classList.add('no-motion');
  const t = state.tabs.find(x => x.id === state.activeId);
  if (t) setOmniboxFromUrl(t.url);
  renderTabs(); renderNav(); updateStar(state.activeId);
  // theme chips endpoint + tokens arrive via events; settings-driven motion
  window.ms.onEvent(async ev => {
    if (ev.type === 'settings' && ev.settings && 'reducedMotion' in ev.settings) {
      document.documentElement.classList.toggle('no-motion', !!ev.settings.reducedMotion);
    }
  });
})();
