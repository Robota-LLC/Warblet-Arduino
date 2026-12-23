// Wire a light sensor or knob to A0. The board sends a percentage once a
// minute and takes no commands. If your board has no A0, use the number of one
// of its analog pins.
//
// Follow "Get a board running" in the README with this sketch. Set Transport
// to HTTP and "Designed for" to Token. Use this example's decoder.star in
// the template. It reads the two bytes from sendTenths() and returns the
// percentage as "value". No device controls are needed.
//
// For values outside -3276.8 to 3276.7 or more than one decimal place,
// use sendNumber() and the text decoder from Button.

#include <Warblet.h>

Warblet board;

void setup() {
  board.begin();                        // settings come from the setup page
  analogReadResolution(10);             // readings from 0 to 1023 on every board
}

void loop() {
  float percent = analogRead(A0) * 100.0 / 1023;
  board.sendTenths(percent);            // arrives as 0.0 to 100.0
  board.wait(60000);                    // a minute, still answering the setup page
}
