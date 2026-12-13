// display_test.h: display-test mode (firmware spec C11, US-1, US-2, AC-5, AC-6). No WiFi.
#pragma once

namespace display_test {

void setup();  // shows the six colour bands
void loop();   // BOOT press -> next frame: factory frame, out/face.bin, then the bands again

}  // namespace display_test
