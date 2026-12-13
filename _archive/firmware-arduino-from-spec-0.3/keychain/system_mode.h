// system_mode.h: the whole keychain: open WiFi access point, DNS, captive-portal plan, the upload
// page and the upload contract in firmware/CONTRACT.md (firmware spec US-3 to US-8, C12 to C16, C23).
#pragma once

namespace system_mode {

enum class CaptivePlan { A_POPUP, B_NO_POPUP };

struct Options {
  CaptivePlan plan;
  bool clearWhiteFirst;  // C23 CLEAR_BEFORE_IMAGE=WHITE
};

void setup(const Options &opts);
void loop();

}  // namespace system_mode
