'use strict';
// ---------------------------------------------------------------------------
// Omnibox navigation policy — sandbox-track port of
// chromium_integration/blackbox/browser/blackbox_omnibox_resolver.cc:
// URL vs search intent, HTTPS upgrade, 6 engines, bang switching.
// ---------------------------------------------------------------------------

const ENGINES = {
  google:     { name: 'Google',      query: 'https://www.google.com/search?q=',            home: 'https://www.google.com/' },
  duckduckgo: { name: 'DuckDuckGo',  query: 'https://duckduckgo.com/?q=',                  home: 'https://duckduckgo.com/', liteQuery: 'https://html.duckduckgo.com/html/?q=' },
  bing:       { name: 'Bing',        query: 'https://www.bing.com/search?q=',              home: 'https://www.bing.com/' },
  brave:      { name: 'Brave Search',query: 'https://search.brave.com/search?q=',          home: 'https://search.brave.com/' },
  startpage:  { name: 'Startpage',   query: 'https://www.startpage.com/sp/search?query=',  home: 'https://www.startpage.com/' },
  ecosia:     { name: 'Ecosia',      query: 'https://www.ecosia.org/search?q=',            home: 'https://www.ecosia.org/' },
};

const BANGS = { '!g': 'google', '!d': 'duckduckgo', '!b': 'bing', '!br': 'brave', '!s': 'startpage', '!e': 'ecosia' };

const HOST_LIKE = /^[a-z0-9][a-z0-9.-]*\.[a-z]{2,}(:\d+)?([/?#].*)?$/i;
const LOCALHOST = /^localhost(:\d+)?([/?#].*)?$/i;
const IPV4 = /^\d{1,3}(\.\d{1,3}){3}(:\d+)?([/?#].*)?$/;

// resolveInput(input, engineId, lite) -> URL string or null.
// Policy mirrors the C++ resolver: explicit scheme passes through; host-like
// input upgrades to HTTPS; everything else becomes a search on the active
// engine (the engine's lite template is used when Lite Mode is on).
function resolveInput(input, engineId, lite) {
  let engine = ENGINES[engineId] ? engineId : 'duckduckgo';
  let q = String(input || '').trim();
  if (!q) return null;
  const bang = q.match(/^(!g|!d|!b|!br|!s|!e)\s+(.+)$/i);
  if (bang) { engine = BANGS[bang[1].toLowerCase()]; q = bang[2].trim(); }
  if (/^blackbox:\/\//i.test(q)) return q;
  if (/^https?:\/\//i.test(q)) return q;
  if (HOST_LIKE.test(q) || LOCALHOST.test(q) || IPV4.test(q)) return 'https://' + q; // HTTPS upgrade
  if (/^(file|about|view-source):/i.test(q)) return null;
  const e = ENGINES[engine];
  const tpl = (lite && e.liteQuery) ? e.liteQuery : e.query;
  return tpl + encodeURIComponent(q);
}

// Omnibox display: show a compact form for http(s) URLs, full text otherwise.
function displayUrl(url) {
  try {
    const u = new URL(url);
    if (u.protocol === 'https:' || u.protocol === 'http:') return u.host + (u.pathname !== '/' ? u.pathname : '') + u.search;
    return url;
  } catch { return url; }
}

module.exports = { ENGINES, BANGS, resolveInput, displayUrl };
