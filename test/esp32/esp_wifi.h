// Core 2.x station erase. Only an empty configuration clears credentials.
#pragma once

#include "Arduino.h"
#include "WiFi.h"

#define WIFI_IF_STA 0
struct wifi_config_t {
  uint8_t ssid[32], password[64];
};

inline esp_err_t esp_wifi_set_config(int interfaceId, wifi_config_t* config) {
  const wifi_config_t empty = {};
  return interfaceId == WIFI_IF_STA && WiFi.running && !memcmp(config, &empty, sizeof empty) &&
                 WiFi.eraseStation() ? ESP_OK : ESP_FAIL;
}
