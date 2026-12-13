// watchdog.h: full restart if an upload or refresh has not completed within G4 = 300 s (firmware spec
// G4, US-7, AC-11). A one-shot esp_timer, armed when an upload or refresh starts and disarmed when the
// refresh completes. The reason is logged before the restart and again on the next boot.
#pragma once
#include <Arduino.h>

namespace watchdog {

void begin();                     // creates the timer; logs the previous restart, if it was ours
void arm(const char *what);       // (re)starts the 300 s countdown; `what` names the operation
void disarm(const char *why);     // stops it
bool armed();

}  // namespace watchdog
