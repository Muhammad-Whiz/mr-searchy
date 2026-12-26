'use strict';
// ---------------------------------------------------------------------------
// Runtime services — crash reporting and update check.
//
// Privacy contract, stated plainly:
//   * Crash reporting is ALWAYS started in LOCAL-ONLY mode: minidumps go to
//     the app's own Crashpad directory on disk and are never uploaded.
//   * Upload is enabled ONLY when the operator sets BLACKBOX_CRASH_ENDPOINT (their
//     own collector). Nothing is sent anywhere by default.
//   * Update check runs ONLY when the operator sets BLACKBOX_UPDATE_URL. No phone-
//     home, no analytics, no version ping in the default configuration.
// ---------------------------------------------------------------------------
const { crashReporter, net, app } = require('electron');

function initRuntime() {
  const crashEndpoint = process.env.BLACKBOX_CRASH_ENDPOINT || '';
  const updateURL = process.env.BLACKBOX_UPDATE_URL || '';

  try {
    crashReporter.start({
      submitURL: crashEndpoint || 'http://127.0.0.1.invalid/unused',
      uploadToServer: !!crashEndpoint,   // local-only unless the operator opted in
      compress: true,
      ignoreSystemCrashReporter: true,
  });
  } catch (e) { /* headless/container Crashpad limits must never stop the app */ }

  async function checkForUpdates() {
    if (!updateURL) return { ok: false, reason: 'no update feed configured (BLACKBOX_UPDATE_URL unset)' };
    try {
      const res = await net.fetch(updateURL);
      const data = await res.json();
      const latest = data.latest || data.version || null;
      const current = app.getVersion();
      return { ok: true, current, latest, updateAvailable: !!(latest && latest !== current) };
    } catch (e) {
      return { ok: false, reason: String(e.message || e) };
    }
  }

  return {
    checkForUpdates,
    crashConfigured: !!crashEndpoint,
    updateConfigured: !!updateURL,
    info() {
      return {
        version: app.getVersion(),
        chrome: process.versions.chrome,
        electron: process.versions.electron,
        node: process.versions.node,
        crashUpload: !!crashEndpoint ? 'operator endpoint' : 'local-only (never uploaded)',
        updateFeed: updateURL || 'none configured',
      };
    },
  };
}

module.exports = { initRuntime };
