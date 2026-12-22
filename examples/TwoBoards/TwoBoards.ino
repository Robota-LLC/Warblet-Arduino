// Press a button on one board to blink the other board's LED. Wire a push
// button between GPIO 4 and GND on each board.
//
// Follow "Get a board running" in the README for each board. Create one
// template. Set Transport to HTTP and "Designed for" to Token. Use this
// example's decoder.star for the press count ("value"). On the second
// device, pick the same template and click Save selection.
//
// In the routine editor, paste pair.star. Under Triggered by, choose
// Devices using template “…” with the name of the template both boards use.
// Set BOARD_A and BOARD_B to each board's Hardware ID, listed under
// Device details and removal on its device page.
// The routine stops with an error until both IDs are set. It sends led:blink
// to the other board on each "button" report. No device controls are needed.

#include <Warblet.h>

// The board's own LED. Some boards name none (a plain ESP32 module, for
// one); pin 2 is the LED on many ESP32 boards, so it is used there. Change
// it to your LED's pin if yours is elsewhere.
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

// The level that lights the LED. Most boards light it on HIGH. Seeed's XIAO
// ESP32-S3 and S3 Plus (GPIO21), ESP32-C6 (GPIO15) and ESP32-C5 (GPIO27)
// light it on LOW, as Seeed's getting-started pages for each board show. On
// another board whose LED lights on LOW, set LOW.
#if defined(ARDUINO_XIAO_ESP32S3) || defined(ARDUINO_XIAO_ESP32S3_PLUS) || defined(ARDUINO_XIAO_ESP32C6) || \
    defined(ARDUINO_XIAO_ESP32C5)
const int LED_ON = LOW;
#else
const int LED_ON = HIGH;
#endif

const int BUTTON_PIN = 4;  // GPIO 4: the pad labeled D3 on a XIAO ESP32-S3

Warblet board;
int presses = 0;
bool wasDown = false;
bool saidHello = false;

void command(String text) {
  if (text == "led:blink") {
    for (int i = 0; i < 3; i++) {       // three blinks, then out
      digitalWrite(LED_BUILTIN, LED_ON);
      board.wait(200);
      digitalWrite(LED_BUILTIN, !LED_ON);
      board.wait(200);
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, !LED_ON);   // start with the LED out
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  board.begin();
  board.onCommand(command);
}

void loop() {
  // The first message adds the board to your account, so say hello once.
  if (!saidHello && board.connected()) {
    saidHello = board.sendNumber(0, "hello");
  }

  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down && !wasDown) {
    presses = presses + 1;
    board.sendNumber(presses, "button");  // the routine sees the "button" tag
  }
  wasDown = down;
  board.wait(20);
}
