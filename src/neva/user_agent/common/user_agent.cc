// Copyright 2017-2018 LG Electronics, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// SPDX-License-Identifier: Apache-2.0

#include "neva/user_agent/common/user_agent.h"

#include "base/command_line.h"
#include "base/logging.h"
#include "components/version_info/version_info.h"
#include "components/embedder_support/user_agent_utils.h"
#include "net/http/http_util.h"
#include "neva/user_agent/common/user_agent_switches.h"
#include "third_party/blink/public/common/user_agent/user_agent_metadata.h"

namespace neva_user_agent {
namespace {

std::string GetProduct() {
  return std::string(version_info::GetProductNameAndVersionForUserAgent());
}

}  // namespace

std::string GetDefaultUserAgent() {
  base::CommandLine* command_line = base::CommandLine::ForCurrentProcess();
  if (command_line->HasSwitch(kUserAgent)) {
    std::string ua = command_line->GetSwitchValueASCII(kUserAgent);
    if (net::HttpUtil::IsValidHeaderValue(ua))
      return ua;
    LOG(WARNING) << "Ignored invalid value for flag --" << kUserAgent;
  }

  std::string product = GetProduct();
  return embedder_support::BuildUserAgentFromProduct(product);
}

bool IsUserAgentClientHintsEnabled() {
  return base::CommandLine::ForCurrentProcess()->HasSwitch(
      kEnableNevaUserAgentClientHints);
}

blink::UserAgentMetadata GetDefaultUserAgentMetadata() {
  if (!base::CommandLine::ForCurrentProcess()->HasSwitch(
          kEnableNevaUserAgentClientHints)) {
    return blink::UserAgentMetadata();
  }

  blink::UserAgentMetadata metadata;
  metadata.mobile = false;
  // Present the client hints as Chrome on Linux, consistent with the user-agent string
  // (BuildUserAgentFromProduct yields "...(X11; Linux x86_64) ... Chrome/<v> Safari/537.36").
  // The previous values advertised a non-standard browser - platform "webOS" is not a
  // Sec-CH-UA-Platform any mainstream browser sends, and a brand list without "Google Chrome"
  // marks the engine as bare Chromium - which makes Google (and others) refuse to sign in
  // ("this browser or app may not be secure").
  metadata.platform = "Linux";
  metadata.platform_version = "";
  metadata.architecture = "x86";
  metadata.bitness = "64";
  metadata.model = "";
  metadata.form_factors = {"Desktop"};
  metadata.full_version = version_info::GetVersionNumber();

  const std::string major = std::string(version_info::GetMajorVersionNumber());
  const std::string full = std::string(version_info::GetVersionNumber());
  // Sec-CH-UA (low entropy): a GREASE brand, Chromium and Google Chrome - the shape real Chrome
  // sends. Sec-CH-UA-Full-Version-List (high entropy) mirrors it with full versions.
  blink::UserAgentBrandList brand_version_list;
  brand_version_list.emplace_back("Not;A=Brand", "99");
  brand_version_list.emplace_back("Chromium", major);
  brand_version_list.emplace_back("Google Chrome", major);
  metadata.brand_version_list = std::move(brand_version_list);

  blink::UserAgentBrandList brand_full_version_list;
  brand_full_version_list.emplace_back("Not;A=Brand", "99.0.0.0");
  brand_full_version_list.emplace_back("Chromium", full);
  brand_full_version_list.emplace_back("Google Chrome", full);
  metadata.brand_full_version_list = std::move(brand_full_version_list);

  return metadata;
}

}  // namespace neva_user_agent
