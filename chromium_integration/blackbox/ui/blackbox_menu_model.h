// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox app menu — the M1 menu structure and its enable/disable
// policy. The views layer renders exactly what BuildAppMenu returns; items
// that would imply features the M1 binary does not have (history browser,
// profile picker, extensions) are deliberately absent until their feature
// code exists — a disabled menu entry for a missing feature is a lie, and
// the directive forbids that.
//
// Every item carries a stable command id (frozen ABI for tests and future
// automation) and a Linux default shortcut. The keyboard layer (M1 wiring)
// registers the shortcuts listed here; there is exactly one source.

#ifndef CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_MENU_MODEL_H_
#define CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_MENU_MODEL_H_

#include <stdint.h>

#include <string>
#include <vector>

namespace blackbox {

enum class BlackboxMenuCommand {
  kNewTab,
  kNewWindow,
  kCloseTab,
  kFind,            // find-in-page (Chromium find bar, M1 wiring)
  kZoomIn,
  kZoomOut,
  kZoomReset,
  kBookmarkThisTab, // toggle bookmark of the active tab
  kOpenDownloads,   // download queue status (blackbox-download-queue wired)
  kOpenSettings,    // theme picker + engine choice + motion preference
  kQuit,
};

enum class BlackboxMenuSection {
  kSession,    // new tab / window / close tab
  kPage,       // find, zoom, bookmark
  kSystem,     // downloads, settings, quit
};

struct BlackboxMenuItem {
  BlackboxMenuCommand command;
  std::string label;       // exact label text the views layer renders
  std::string shortcut;    // Linux default accelerator, "" when none
  BlackboxMenuSection section;
  bool enabled = true;
};

// Live context the menu policy reacts to (filled by the browser each build).
struct BlackboxMenuContext {
  int open_tab_count = 1;
  int downloads_active = 0;      // transfers in flight
  double zoom_percent = 100.0;   // active tab zoom
  bool bookmarked = false;       // active tab already bookmarked
  bool find_active = false;      // find bar open on the active tab
};

// Builds the complete M1 menu. Order and grouping are part of the product
// contract; unit tests pin them.
std::vector<BlackboxMenuItem> BuildAppMenu(const BlackboxMenuContext& context);

// Zoom steps used by the zoom commands (Chromium-compatible table).
double NextZoomIn(double current);
double NextZoomOut(double current);
bool IsZoomReset(double current);

// The accelerator registry: every shortcut in the menu, deduplicated and
// conflict-checked. Returns false on a duplicate binding (a build-host gate,
// because silent shortcut conflicts are invisible in code review).
bool ShortcutsAreConflictFree(const std::vector<BlackboxMenuItem>& items);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_MENU_MODEL_H_
