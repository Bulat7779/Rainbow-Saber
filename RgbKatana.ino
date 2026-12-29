// Rainbow Saber  •  ESP32 Dev Module (WROOM-32, CH340C)
// Arduino-ESP32 3.x, FastLED. Build the sketch with the headers in the same folder.
#include "Config.h"
#include "Controller.h"

void setup() { saber::begin(); }
void loop()  { saber::tick(); }
