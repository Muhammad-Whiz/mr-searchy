'use strict';
// ---------------------------------------------------------------------------
// JSON persistence — sandbox-track port of the store semantics in
// blackbox_settings_store / blackbox_bookmark_store (bounded, atomic, deterministic).
// ---------------------------------------------------------------------------
const fs = require('fs');
const path = require('path');

class JsonStore {
  constructor(file, initial) {
    this.file = file;
    this.data = initial;
    this._timer = null;
    try {
      if (fs.existsSync(file)) this.data = JSON.parse(fs.readFileSync(file, 'utf8'));
    } catch (e) { /* corrupt file: keep initial, do not crash the browser */ }
  }
  flush() {
    if (this._timer) { clearTimeout(this._timer); this._timer = null; }
    try {
      fs.mkdirSync(path.dirname(this.file), { recursive: true });
      const tmp = this.file + '.tmp';
      fs.writeFileSync(tmp, JSON.stringify(this.data));
      fs.renameSync(tmp, this.file);
    } catch (e) { /* disk issues must never take the browser down */ }
  }
  flushSoon() {
    if (this._timer) return;
    this._timer = setTimeout(() => { this._timer = null; this.flush(); }, 400);
  }
}

const HISTORY_CAP = 5000;

class History {
  constructor(file) { this.store = new JsonStore(file, []); }
  all() { return this.store.data; }
  add(entry) { // {url, title, ts}
    this.store.data.push({ url: entry.url, title: entry.title || entry.url, ts: entry.ts || Date.now() });
    if (this.store.data.length > HISTORY_CAP) this.store.data.splice(0, this.store.data.length - HISTORY_CAP);
    this.store.flushSoon();
  }
  retitle(url, title) {
    for (let i = this.store.data.length - 1; i >= 0; i--) {
      if (this.store.data[i].url === url) { this.store.data[i].title = title; break; }
    }
    this.store.flushSoon();
  }
  search(q, limit = 6) {
    const s = q.toLowerCase();
    return this.store.data.filter(e => (e.title + ' ' + e.url).toLowerCase().includes(s)).slice(-limit).reverse();
  }
  recent(limit = 10) { return this.store.data.slice(-limit).reverse(); }
  clear() { this.store.data = []; this.store.flush(); }
}

class Bookmarks {
  constructor(file) { this.store = new JsonStore(file, []); }
  all() { return this.store.data; }
  has(url) { return this.store.data.some(b => b.url === url); }
  add(b) { if (!this.has(b.url)) { this.store.data.push({ url: b.url, title: b.title || b.url, ts: Date.now() }); this.store.flushSoon(); } }
  remove(url) { this.store.data = this.store.data.filter(b => b.url !== url); this.store.flushSoon(); }
}

class Settings {
  constructor(file) {
    this.store = new JsonStore(file, {
      theme: 'graphite-glass', glass: 'subtle', engine: 'duckduckgo',
      lite: false, reducedMotion: false, homepage: 'blackbox://newtab',
    });
  }
  get() { return this.store.data; }
  set(patch) { Object.assign(this.store.data, patch); this.store.flush(); return this.get(); }
}

module.exports = { JsonStore, History, Bookmarks, Settings, HISTORY_CAP };
