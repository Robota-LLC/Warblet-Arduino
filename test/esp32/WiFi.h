// The ESP32 core's WiFi object, as far as src/WarbletBoard.cpp uses it.
// PC stand-in: it joins whatever it is given.
#pragma once

#include <string>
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
  void persistent(bool enabled) { nextPersistent_ = enabled; }
  bool mode(int m) {
    if (!m) {
      running = false;
      active.clear();
    } else if (!running) {
      running = true;
      persistent_ = nextPersistent_;
    }
    return true;
  }
  void begin(const char* ssid, const char* = nullptr) {
    active = ssid;
    if (persistent_) flash = active;
  }
  int status() { return active.empty() ? WL_DISCONNECTED : WL_CONNECTED; }
  bool disconnect(bool off = false, bool erase = false) {
    active.clear();
    if (erase && eraseFails) return false;
    if (erase && persistent_) flash.clear();
    if (off) mode(WIFI_OFF);
    return true;
  }

 private:
  bool persistent_ = true, nextPersistent_ = true;
};
extern SimWiFi WiFi;

inline bool SimWiFi::Station::begin(bool connect) {
  WiFi.mode(WIFI_STA);
  if (connect) WiFi.active = WiFi.flash;
  return true;
}
