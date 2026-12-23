// ESP-IDF 4.4 on Arduino core 2.x, 5.5.5 on core 3.3.12.
#pragma once

#if ESP_ARDUINO_VERSION_MAJOR < 3
#define ESP_IDF_VERSION_MAJOR 4
#define ESP_IDF_VERSION_MINOR 4
#define ESP_IDF_VERSION_PATCH 0
#else
#define ESP_IDF_VERSION_MAJOR 5
#define ESP_IDF_VERSION_MINOR 5
#define ESP_IDF_VERSION_PATCH 5
#endif
