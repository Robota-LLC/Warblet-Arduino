// The ESP32 core's WiFi object, as far as src/WarbletBoard.cpp uses it.
// PC stand-in. Track even a brief join from saved driver credentials.
#pragma once

#include <string>
#include "Arduino.h"
#define WIFI_OFF 0
#define WIFI_STA 1
#define WL_CONNECTED 3
#define WL_DISCONNECTED 6

class SimWiFi {
 public:
  struct Station {
    bool begin(bool connect);
  } STA;
  std::string flash, active;
  bool eraseFails = false;
  bool running = false;
  bool autoConnect = false;
  int savedJoins = 0;
  void persistent(bool enabled) { nextPersistent_ = enabled; }
  bool mode(int m) {
    if (!m) {
      running = false;
      active.clear();
    } else if (!running) {
      running = true;
      persistent_ = nextPersistent_;
      if (autoConnect) joinSaved();
    }
    return true;
  }
  void begin() { reconnect(); }
  bool reconnect() {
    mode(WIFI_STA);
    return joinSaved();
  }
  void begin(const char* ssid, const char* = nullptr) {
    mode(WIFI_STA);
    active = ssid;
    if (persistent_) flash = active;
  }
  int status() { return active.empty() ? WL_DISCONNECTED : WL_CONNECTED; }
  bool eraseStation() {
    if (eraseFails) return false;
    if (persistent_) flash.clear();
    return true;
  }
  bool disconnect(bool off = false, bool erase = false) {
    active.clear();
    // Core 2.x reports the disconnect result even if the flash write failed.
    if (erase && !eraseStation() && ESP_ARDUINO_VERSION_MAJOR >= 3) return false;
    if (off) mode(WIFI_OFF);
    return true;
  }

 private:
  bool joinSaved() {
    if (flash.empty()) return false;
    active = flash;
    savedJoins++;
    return true;
  }
  bool persistent_ = true, nextPersistent_ = true;
};
extern SimWiFi WiFi;

inline bool SimWiFi::Station::begin(bool connect) {
  WiFi.mode(WIFI_STA);
  if (connect) WiFi.reconnect();
  return true;
}
