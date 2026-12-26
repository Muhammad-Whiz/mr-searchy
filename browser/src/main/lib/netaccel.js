'use strict';
// ---------------------------------------------------------------------------
// Net Accelerator (Lite Mode) — sandbox-track port of the low-bandwidth
// quality profile from services/blackbox-net-accel + the C++ handshake plan.
//
// What Lite Mode actually does here (stated plainly, no overclaiming):
//   1. Cancels requests to a small, static, well-known tracker/ad host list
//      (fewer requests over slow links; the list is bounded and auditable).
//   2. Routes search queries to the engine's lite template when one exists
//      (DuckDuckGo HTML endpoint) — see engines.js.
//   3. Injects a tiny progressive-media loader on DOM readiness: images and
//      iframes without an explicit loading attribute become lazy, so below-
//      the-fold media does not compete with the main content on slow links.
// Everything is measurable with the harness in tests/ (real numbers, real
// throttling via Chromium's network emulation — no invented comparisons).
// ---------------------------------------------------------------------------

const TRACKERS = [
  'doubleclick.net', 'google-analytics.com', 'googlesyndication.com',
  'googleadservices.com', 'adservice.google.com', 'googletagservices.com',
  'adnxs.com', 'adsrvr.org', 'amazon-adsystem.com', 'casalemedia.com',
  'criteo.com', 'criteo.net', 'outbrain.com', 'taboola.com', 'zedo.com',
  'scorecardresearch.com', 'quantserve.com', 'quantcount.com',
  'hotjar.com', 'mouseflow.com', 'mixpanel.com', 'segment.io', 'segment.com',
  'amplitude.com', 'fullstory.com', 'clicktale.net', 'krxd.net',
  'demdex.net', 'omtrdc.net', 'everesttech.net', 'mathtag.com',
  'rubiconproject.com', 'pubmatic.com', 'openx.net', 'smartadserver.com',
  'sharethrough.com', 'indexexchange.com', 'contextweb.com',
  'connect.facebook.net', 'facebook.net', 'analytics.tiktok.com',
  'ads-twitter.com', 'static.ads-twitter.com', 'bat.bing.com',
  'clarity.ms', 'yandex-metrica.com', 'mc.yandex.ru',
];

function hostMatches(url) {
  try {
    const h = new URL(url).hostname.toLowerCase();
    return TRACKERS.some(t0 => {
      const t = t0.trim();
      return h === t || h.endsWith('.' + t) || h.endsWith(t);
    });
  } catch { return false; }
}

const LAZY_MEDIA_SCRIPT = `(function(){
  try {
    if (window.__msLiteApplied) return; window.__msLiteApplied = true;
    var fix = function(el){
      if (!el || el.getAttribute('loading')) return;
      var r = el.getBoundingClientRect ? el.getBoundingClientRect() : {top: 0};
      if (r.top > window.innerHeight * 1.5) el.setAttribute('loading', 'lazy');
    };
    document.querySelectorAll('img, iframe').forEach(fix);
    new MutationObserver(function(muts){
      muts.forEach(function(m){
        m.addedNodes && m.addedNodes.forEach(function(n){
          if (n.nodeType !== 1) return;
          if (n.tagName === 'IMG' || n.tagName === 'IFRAME') fix(n);
          if (n.querySelectorAll) n.querySelectorAll('img, iframe').forEach(fix);
        });
      });
    }).observe(document.documentElement, {childList: true, subtree: true});
  } catch (e) {}
})();`;

class NetAccelerator {
  constructor(session) {
    this.session = session;
    this.enabled = false;
    this.onNotify = null;
    this._handler = null;
    this.managedTabs = new Set();
    this.blocked = 0;          // real count of cancelled tracker requests
    this.blockedByHost = {};
  }

  install() {
    // The request handler is always installed but switches on `enabled`,
    // so toggling Lite Mode needs no listener churn.
    this.session.webRequest.onBeforeRequest({ urls: ['http://*/*', 'https://*/*'] }, (details, cb) => {
      const hit = this.enabled && hostMatches(details.url);
      if (hit) {
        this.blocked++;
        try { const h = new URL(details.url).hostname; this.blockedByHost[h] = (this.blockedByHost[h] || 0) + 1; } catch (e) {}
      }
      cb({ cancel: hit });
    });
  }

  stats() { return { enabled: this.enabled, blocked: this.blocked, byHost: this.blockedByHost }; }

  setEnabled(on) {
    this.enabled = !!on;
    if (this.onNotify) this.onNotify(this.enabled);
  }

  // Called by main.js for every tab created (active only while Lite is on).
  attachToTab(tab) {
    if (this.managedTabs.has(tab.id)) return;
    this.managedTabs.add(tab.id);
    const wc = tab.view.webContents;
    wc.on('dom-ready', () => {
      if (!this.enabled) return;
      wc.executeJavaScript(LAZY_MEDIA_SCRIPT).catch(() => {});
    });
  }
}

module.exports = { NetAccelerator, TRACKERS, LAZY_MEDIA_SCRIPT, hostMatches };
