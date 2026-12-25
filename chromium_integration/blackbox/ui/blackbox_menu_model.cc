// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_menu_model.h"

#include <set>

namespace blackbox {

namespace {

constexpr double kZoomSteps[] = {
    25.0, 33.0, 50.0, 67.0, 75.0, 80.0, 90.0,
    100.0, 110.0, 125.0, 150.0, 175.0, 200.0, 250.0, 300.0};

constexpr int kZoomStepCount = 15;

constexpr double kZoomEpsilon = 0.01;

}  // namespace

std::vector<BlackboxMenuItem> BuildAppMenu(const BlackboxMenuContext& context) {
  std::vector<BlackboxMenuItem> items;

  // --- session section ---
  items.push_back({BlackboxMenuCommand::kNewTab, "New tab", "Ctrl+T",
                   BlackboxMenuSection::kSession, true});
  items.push_back({BlackboxMenuCommand::kNewWindow, "New window", "Ctrl+N",
                   BlackboxMenuSection::kSession, true});
  // Close tab is always available: on the last tab it closes the window
  // (Chromium behavior; the close-confirmation policy lives in
  // blackbox_window_controls and still applies).
  items.push_back({BlackboxMenuCommand::kCloseTab, "Close tab", "Ctrl+W",
                   BlackboxMenuSection::kSession, true});

  // --- page section ---
  items.push_back({BlackboxMenuCommand::kFind,
                   context.find_active ? "Close find bar" : "Find…", "Ctrl+F",
                   BlackboxMenuSection::kPage, true});
  items.push_back({BlackboxMenuCommand::kZoomIn, "Zoom in", "Ctrl++",
                   BlackboxMenuSection::kPage, NextZoomIn(context.zoom_percent) >
                                              context.zoom_percent});
  items.push_back({BlackboxMenuCommand::kZoomOut, "Zoom out", "Ctrl+-",
                   BlackboxMenuSection::kPage, NextZoomOut(context.zoom_percent) <
                                             context.zoom_percent});
  items.push_back({BlackboxMenuCommand::kZoomReset, "Reset zoom", "Ctrl+0",
                   BlackboxMenuSection::kPage, !IsZoomReset(context.zoom_percent)});
  items.push_back(
      {BlackboxMenuCommand::kBookmarkThisTab,
       context.bookmarked ? "Remove bookmark" : "Bookmark this tab", "Ctrl+D",
       BlackboxMenuSection::kPage, true});

  // --- system section ---
  items.push_back({BlackboxMenuCommand::kOpenDownloads,
                   context.downloads_active > 0
                       ? "Downloads (in progress)"
                       : "Downloads",
                   "Ctrl+J", BlackboxMenuSection::kSystem, true});
  items.push_back({BlackboxMenuCommand::kOpenSettings, "Settings…", "Ctrl+,",
                   BlackboxMenuSection::kSystem, true});
  items.push_back({BlackboxMenuCommand::kQuit, "Quit", "Ctrl+Q",
                   BlackboxMenuSection::kSystem, true});

  return items;
}

double NextZoomIn(double current) {
  for (int i = 0; i < kZoomStepCount; ++i) {
    if (kZoomSteps[i] > current + kZoomEpsilon) {
      return kZoomSteps[i];
    }
  }
  return kZoomSteps[kZoomStepCount - 1];
}

double NextZoomOut(double current) {
  for (int i = kZoomStepCount - 1; i >= 0; --i) {
    if (kZoomSteps[i] < current - kZoomEpsilon) {
      return kZoomSteps[i];
    }
  }
  return kZoomSteps[0];
}

bool IsZoomReset(double current) {
  for (int i = 0; i < kZoomStepCount; ++i) {
    if (kZoomSteps[i] > current - kZoomEpsilon &&
        kZoomSteps[i] < current + kZoomEpsilon) {
      return kZoomSteps[i] == 100.0;
    }
  }
  return false;
}

bool ShortcutsAreConflictFree(const std::vector<BlackboxMenuItem>& items) {
  std::set<std::string> seen;
  for (const auto& item : items) {
    if (item.shortcut.empty()) {
      continue;
    }
    if (!seen.insert(item.shortcut).second) {
      return false;
    }
  }
  return true;
}

}  // namespace blackbox
