// USB through Warblet.cpp and the ESP32 adapter, with power cuts at
// Preferences::putString. Only the driver and NVS are stand-ins.
#include <fstream>
#include <sstream>
#include "Warblet.h"
#include "WarbletBoard.h"
#include "Preferences.h"
#include "WiFi.h"

namespace {
int failures = 0;
std::string name, caps, ownCaps;

void check(bool ok, const std::string& what) {
  if (!ok) {
    printf("FAIL  %s: %s\n", name.c_str(), what.c_str());
    failures++;
  }
}

void powerCycle() {
  Serial = SimSerial();
  WiFi.mode(WIFI_OFF);
  WiFi.persistent(true);
  WiFi.autoConnect = false;
  WiFi.savedJoins = 0;
  Preferences::cut() = Preferences::None;
}

// A later sketch can start from the driver's copy on any of these paths.
void trySavedNetwork(bool saved) {
  WiFi.mode(WIFI_OFF);
  WiFi.begin();
  check((!WiFi.active.empty()) == saved, "begin without credentials");
  WiFi.disconnect();
  check(WiFi.reconnect() == saved, "reconnect");
  WiFi.mode(WIFI_OFF);
  WiFi.autoConnect = true;
  WiFi.mode(WIFI_STA);
  check((!WiFi.active.empty()) == saved, "automatic connection at startup");
  powerCycle();
}

void start(Warblet& board, bool own) {
  if (own) {
    WiFi.persistent(false);
    WiFi.begin("sketch", "password");
    board.beginWithOwnWiFi();
  } else {
    board.begin();
  }
}

void verify(Warblet& board, const std::string& after, bool ready, const std::string& nets, bool own) {
  board.loop();
  check(board.connected() == ready, "ready");
  check(!WiFi.savedJoins, "no stale join, even while changing networks");
  if (own) check(WiFi.active == "sketch" && WiFi.flash == "obsolete", "sketch still owns the driver");
  char record[warblet::kSettingsTextMax];
  size_t len = 0;
  check(warblet::board::loadSettings(record, sizeof record, len) && after == record, "saved settings");
  Serial.type("CHIRP?\n");
  board.wait(5);
  std::string end = own ? " radios=wifi caps=" + ownCaps : " nets=" + nets + " caps=" + caps;
  check(Serial.out.find(end + "\r\n") != std::string::npos, "announce");
  if (own) check(Serial.out.find(" nets=") == std::string::npos, "no network count");
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 1;
  std::ifstream vectors(argv[1]);
  std::getline(vectors, caps);
  std::getline(vectors, ownCaps);
  name = "driver control";
  WiFi.flash = "obsolete";
  trySavedNetwork(true);
  std::string line;
  int pushes = 0, ownPushes = 0, cuts = 0;
  while (std::getline(vectors, line)) {
    std::istringstream in(line);
    std::string profile, stored, push, answer, after, ready, nets, cut;
    for (auto field : {&name, &profile, &stored, &push, &answer, &after, &ready, &nets, &cut})
      if (!std::getline(in, *field, '\t')) return 1;
    bool own = profile == "own";
    if (own) ownPushes++;
    powerCycle();
    WiFi.flash = "obsolete";  // a driver credential left by the previous library
    check(warblet::board::saveSettings(stored.c_str(), stored.size()), "seed old record");
    Warblet board;
    start(board, own);
    board.loop();
    Serial.type("CHIRP+ " + push + "\n");
    if (cut == "before-commit") Preferences::cut() = Preferences::BeforeCommit;
    if (cut == "committed-before-ok") Preferences::cut() = Preferences::AfterCommit;
    bool interrupted = false;
    try {
      board.wait(20);
    } catch (Preferences::Cut point) {
      interrupted = point == Preferences::cut();
    }
    check(interrupted == (Preferences::cut() != Preferences::None), "reached cut");
    if (interrupted) {
      check(Serial.out.find("CHIRP=") == std::string::npos, "no premature reply");
    } else {
      check(Serial.out.find(answer + "\r\n") != std::string::npos, answer);
      if (answer == "CHIRP= ok") check(Serial.flushedAt != 0, "flushed ok");
    }
    if (cut == "-") {
      pushes++;
      verify(board, after, ready == "1", nets, own);
    } else {
      cuts++;
    }
    bool changesWifi = push.find("\"forgetWifi\"") != std::string::npos ||
                       push.find("\"ssid\"") != std::string::npos;
    if (changesWifi && answer == "CHIRP= ok" && cut != "before-commit")
      check(WiFi.flash.empty(), "old driver credentials removed before commit");
    powerCycle();
    Warblet restarted;
    start(restarted, own);
    verify(restarted, after, ready == "1", nets, own);
    if (changesWifi && answer == "CHIRP= ok" && cut != "before-commit") {
      check(WiFi.flash.empty(), "joining leaves no driver credentials");
      trySavedNetwork(false);
    }
  }
  name = "driver failure";
  WiFi.eraseFails = true;
  for (const char* push : {"{\"forgetWifi\":true}", "{\"ssid\":\"new\",\"pass\":\"pw\"}"}) {
    powerCycle();
    WiFi.flash = "obsolete";
    std::string before = "{\"ssid\":\"old\",\"pass\":\"pw\"}";
    check(warblet::board::saveSettings(before.c_str(), before.size()), "seed network");
    Warblet board;
    board.begin();
    Serial.type(std::string("CHIRP+ ") + push + "\n");
    board.wait(10);
    check(Serial.out.find("CHIRP= err store-failed") != std::string::npos &&
          Serial.out.find("CHIRP= ok") == std::string::npos && WiFi.flash == "obsolete" &&
          Preferences::store()["warblet/settings"] == before, "erase failure refuses save");
  }
  name = "restart timing";
  powerCycle();
  WiFi.eraseFails = false;
  Warblet fresh;
  fresh.begin();
  int restarts = ESP.restarts;
  Serial.type("CHIRP+ {\"hwid\":\"new-id\",\"token\":\"new-token\"}\n");
  fresh.loop();
  check(ESP.restarts == restarts + 1 && Serial.flushedAt && millis() - Serial.flushedAt >= 100,
        "at least 100 ms after flush");
  printf("v1.10 core %d.x: %d pushes (%d own), %d cuts, %d failures\n",
         ESP_ARDUINO_VERSION_MAJOR, pushes, ownPushes, cuts, failures);
  return failures || pushes < 28 || ownPushes < 5 || cuts != 9;
}
