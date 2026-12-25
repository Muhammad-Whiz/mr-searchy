// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_browser_client.h"

#include "base/strings/stringprintf.h"
#include "chrome/browser/blackbox/common/blackbox_version.h"

namespace blackbox {

std::string BlackboxBrowserClient::GetUserAgent() {
  if (user_agent_cache_.empty()) {
    // Full stock UA first (compatibility is the priority); the product token
    // is appended as a distinct marker so server-side analytics can identify
    // the product without pretending to be Chrome.
    user_agent_cache_ =
        base::StringPrintf("%s Blackbox/%s", ChromeBrowserClient::GetUserAgent().c_str(),
                           kBlackboxVersion);
  }
  return user_agent_cache_;
}

}  // namespace blackbox
