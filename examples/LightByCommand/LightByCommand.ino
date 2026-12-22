// Switch the board's LED from its device page. The board checks for commands
// over HTTPS every 10 seconds.
//
// Follow "Get a board running" in the README. In the template, set
// Transport to HTTP and "Designed for" to Token. This example's decoder.star
// returns the LED setting as "value" (1 for on, 0 for off).
//
// Device controls
//   + Switch   Label = LED, Control = Send command text, State field = value
//              Sends when switched on = led:on
//              Sends when switched off = led:off
//   + Button   Label = Blink, Sends = led:blink (three blinks)
//
// After startup the board reports only in response to a command. Press On
// once if LED shows "?". The switch shows what the sketch set. Check the
// LED itself to see whether it lit.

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

Warblet board;
bool saidHello = false;
bool ledLit = false;                    // what the sketch set: true is lit

void setLed(bool lit) {
  ledLit = lit;
  digitalWrite(LED_BUILTIN, lit ? LED_ON : !LED_ON);
}

void command(String text) {
  if (text == "led:on") {
    setLed(true);
  } else if (text == "led:off") {
    setLed(false);
  } else if (text == "led:blink") {
    bool was = ledLit;
    for (int i = 0; i < 3; i++) {       // three blinks, then as it was
      setLed(!was);
      board.wait(200);
      setLed(was);
      board.wait(200);
    }
  } else {
    Serial.println("unknown command: " + text);
    return;
  }
  board.sendNumber(ledLit ? 1 : 0, "led");  // 1 when the sketch lit it
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  setLed(false);                        // start with the LED out
  board.firmware("v0.2.0");             // this sketch's version, which the board tells the setup page
  board.begin();
  board.onCommand(command);             // run command() when one arrives
}

void loop() {
  // The first message adds the board to your account, so say hello once.
  if (!saidHello && board.connected()) {
    saidHello = board.sendNumber(0, "led");
  }
  board.wait(100);                      // checks for commands, then calls command()
}
