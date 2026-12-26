'use strict';
// Unit gates for the pure browser-shell logic. These run with plain Node
// (no display, no Electron) inside tests/run.js — first gate of every run.
const { test } = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');

const { resolveInput, displayUrl, ENGINES, BANGS } = require('../../src/main/lib/engines');
const themes = require('../../src/main/lib/themes');
const { TRACKERS, hostMatches } = require('../../src/main/lib/netaccel');
const { History, Bookmarks, Settings, HISTORY_CAP, JsonStore } = require('../../src/main/lib/store');

// ---------------------------------------------------------------- engines
test('engines: explicit https passes through untouched', () => {
  assert.strictEqual(resolveInput('https://example.com/a?b=1', 'duckduckgo', false), 'https://example.com/a?b=1');
});
test('engines: host-like input upgrades to HTTPS', () => {
  assert.strictEqual(resolveInput('example.com', 'duckduckgo', false), 'https://example.com');
  assert.strictEqual(resolveInput('example.com:8080/x', 'duckduckgo', false), 'https://example.com:8080/x');
  assert.strictEqual(resolveInput('192.168.1.1:3000', 'duckduckgo', false), 'https://192.168.1.1:3000');
  assert.strictEqual(resolveInput('localhost:3000', 'duckduckgo', false), 'https://localhost:3000');
});
test('engines: plain text becomes a search on the active engine', () => {
  const u = resolveInput('browser benchmarks', 'duckduckgo', false);
  assert.ok(u.startsWith('https://duckduckgo.com/?q='), u);
  assert.ok(u.includes('browser%20benchmarks'), u);
});
test('engines: Lite Mode uses the engine lite template when it exists', () => {
  const u = resolveInput('fast browser', 'duckduckgo', true);
  assert.ok(u.startsWith('https://html.duckduckgo.com/html/?q='), u);
  assert.strictEqual(ENGINES.duckduckgo.liteQuery, 'https://html.duckduckgo.com/html/?q=');
});
test('engines: bangs switch engines', () => {
  for (const [bang, id] of Object.entries(BANGS)) {
    const u = resolveInput(bang + ' test', 'duckduckgo', false);
    assert.ok(u.startsWith(ENGINES[id].query), `${bang} -> ${id}`);
  }
});
test('engines: dangerous schemes are rejected, unknown engine falls back', () => {
  assert.strictEqual(resolveInput('file:///etc/passwd', 'duckduckgo', false), null);
  assert.strictEqual(resolveInput('view-source:http://x', 'duckduckgo', false), null);
  assert.strictEqual(resolveInput('', 'duckduckgo', false), null);
  assert.ok(resolveInput('hi', 'not-an-engine', false).startsWith('https://duckduckgo.com'));
});
test('engines: displayUrl shows the compact form', () => {
  assert.strictEqual(displayUrl('https://example.com/'), 'example.com');
  assert.strictEqual(displayUrl('https://example.com/a?q=1'), 'example.com/a?q=1');
  assert.strictEqual(displayUrl('blackbox://newtab'), 'blackbox://newtab');
});

// ---------------------------------------------------------------- themes
test('themes: exactly 9 themes, 3 glass levels', () => {
  assert.strictEqual(themes.THEME_IDS.length, 9);
  assert.deepStrictEqual(themes.GLASS_LEVELS, ['opaque', 'subtle', 'clear']);
});
test('themes: every (theme, level) pair resolves without throwing', () => {
  for (const t of themes.THEME_IDS) {
    for (const g of themes.GLASS_LEVELS) {
      for (const cap of ['full', 'basic', 'none']) {
        const r = themes.resolve(t, g, cap);
        assert.strictEqual(r.themeId, t);
        assert.match(r.bg, /^rgba\(/);
        assert.match(r.surface, /^rgba\(/);
      }
    }
  }
});
test('themes: mechanical glass downgrade is exact, never cosmetic', () => {
  assert.strictEqual(themes.resolveGlassLevel('clear', 'none'), 'opaque');
  assert.strictEqual(themes.resolveGlassLevel('clear', 'basic'), 'subtle');
  assert.strictEqual(themes.resolveGlassLevel('clear', 'full'), 'clear');
  assert.strictEqual(themes.resolveGlassLevel('opaque', 'none'), 'opaque');
});
test('themes: glass params blur is monotonic (0 < subtle < clear)', () => {
  const a = themes.glassParams('graphite-glass', 'opaque');
  const b = themes.glassParams('graphite-glass', 'subtle');
  const c = themes.glassParams('graphite-glass', 'clear');
  assert.strictEqual(a.blur, 0);
  assert.ok(b.blur > a.blur && c.blur > b.blur);
});
test('themes: unknown theme/level falls back to defaults, never crashes', () => {
  const r = themes.resolve('not-a-theme', 'not-a-level', 'full');
  assert.strictEqual(r.themeId, themes.DEFAULTS.theme);
  assert.ok(['opaque', 'subtle', 'clear'].includes(r.level));
});
test('themes: cssText emits the full token contract', () => {
  const css = themes.cssText(themes.resolve('daylight', 'opaque', 'full'));
  for (const tok of ['--blackbox-bg', '--blackbox-surface', '--blackbox-accent', '--blackbox-accent-2', '--blackbox-text', '--blackbox-divider',
                     '--blackbox-dur', '--blackbox-ease', '--blackbox-theme-id', '--blackbox-glass']) {
    assert.ok(css.includes(tok), tok);
  }
});

// ---------------------------------------------------------------- netaccel
test('netaccel: tracker host list is bounded, deduped, trimmed', () => {
  const set = new Set(TRACKERS.map(t => t.trim()));
  assert.strictEqual(set.size, TRACKERS.length, 'list must not contain duplicate hosts');
  assert.ok(TRACKERS.length < 200, 'list stays auditable');
});
test('netaccel: hostMatches blocks tracker hosts incl. subdomains', () => {
  assert.strictEqual(hostMatches('https://securepubads.g.doubleclick.net/tag/js/gpt.js'), true);
  assert.strictEqual(hostMatches('https://www.google-analytics.com/analytics.js'), true);
  assert.strictEqual(hostMatches('https://bat.bing.com/bat.js'), true);
});
test('netaccel: benign hosts never match (incl. the trimmed-list entry)', () => {
  assert.strictEqual(hostMatches('https://example.com/'), false);
  assert.strictEqual(hostMatches('https://news.ycombinator.com/'), false);
  assert.strictEqual(hostMatches('https://www.indexexchange.com/anything'), true, 'trimmed list entry must still match');
  assert.strictEqual(hostMatches('not a url'), false);
});

// ---------------------------------------------------------------- store
test('store: atomic JsonStore round-trips and survives corrupt files', () => {
  const f = path.join(os.tmpdir(), `blackbox-store-${process.pid}.json`);
  fs.writeFileSync(f, '{corrupt!!');
  const s = new JsonStore(f, { a: 1 });
  assert.strictEqual(s.data.a, 1, 'corrupt file falls back to initial');
  s.data = { a: 42 }; s.flush();
  assert.strictEqual(JSON.parse(fs.readFileSync(f, 'utf8')).a, 42);
  fs.rmSync(f, { force: true });
});
test('store: History is capped and searchable', () => {
  const f = path.join(os.tmpdir(), `blackbox-hist-${process.pid}.json`);
  const h = new History(f);
  for (let i = 0; i < HISTORY_CAP + 25; i++) h.add({ url: `https://x.com/${i}`, title: `page ${i}`, ts: 1000 + i });
  h.store.flush();
  assert.strictEqual(h.all().length, HISTORY_CAP, 'history hard cap');
  assert.ok(h.search('page 42', 3).length >= 1);
  h.clear();
  assert.strictEqual(h.all().length, 0);
  fs.rmSync(f, { force: true });
});
test('store: Bookmarks add/has/remove and Settings defaults', () => {
  const dir = os.tmpdir();
  const b = new Bookmarks(path.join(dir, `blackbox-bm-${process.pid}.json`));
  b.add({ url: 'https://example.com', title: 'Example' });
  assert.ok(b.has('https://example.com'));
  b.add({ url: 'https://example.com' });
  assert.strictEqual(b.all().length, 1, 'no duplicates');
  b.remove('https://example.com');
  assert.strictEqual(b.has('https://example.com'), false);
  const s = new Settings(path.join(dir, `blackbox-st-${process.pid}.json`));
  const d = s.get();
  for (const k of ['theme', 'glass', 'engine', 'lite', 'reducedMotion', 'homepage']) assert.ok(k in d, k);
  s.set({ theme: 'ocean-deep' });
  assert.strictEqual(s.get().theme, 'ocean-deep');
});
