// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Product BrowserClient. Installed in place of the default ChromeBrowserClient
// at the client construction site by the startup patch
// (patches/0001-install-blackbox-browser-client.patch). All unlisted
// behavior is inherited unchanged from ChromeBrowserClient — this class is a
// thin, auditable extension point, not a behavior fork.

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BB_BLACKBOX_BROWSER_CLIENT_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BB_BLACKBOX_BROWSER_CLIENT_H_

#include <string>

#include "chrome/browser/chrome_browser_client.h"

namespace blackbox {

class BlackboxBrowserClient : public ChromeBrowserClient {
 public:
  BlackboxBrowserClient() = default;
  ~BlackboxBrowserClient() override = default;

  BlackboxBrowserClient(const BlackboxBrowserClient&) = delete;
  BlackboxBrowserClient& operator=(const BlackboxBrowserClient&) = delete;

  // content::ContentBrowserClient:
  // Appends the "Blackbox/<version>" product token to the stock UA string.
  // The token is cached after first computation (UI-thread contract inherited
  // from the upstream override site).
  std::string GetUserAgent() override;

 private:
  std::string user_agent_cache_;
};

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BB_BLACKBOX_BROWSER_CLIENT_H_
