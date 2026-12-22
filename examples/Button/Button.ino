// Wire a push button between GPIO 4 and GND. Each press sends the running
// count as text tagged "button".
//
// Follow "Get a board running" in the README with this sketch. Press the
// button after USB setup to send the first message and add the board to
// your account. Set Transport to HTTP and "Designed for" to Token.
// The template's decoder.star turns the count into a number named "value".
// Press again after saving to see it. No device controls are needed.

#include <Warblet.h>

const int BUTTON_PIN = 4;  // GPIO 4: the pad labeled D3 on a XIAO ESP32-S3

Warblet board;
int presses = 0;
bool wasDown = false;

void setup() {
  board.begin();
  pinMode(BUTTON_PIN, INPUT_PULLUP);    // reads LOW while pressed
}

void loop() {
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down && !wasDown) {               // the moment it goes down
    presses = presses + 1;
    board.sendNumber(presses, "button");
  }
  wasDown = down;
  board.wait(20);                       // ignore the bounce of the contacts
}
