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
std::string name, caps;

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
  Preferences::cut() = Preferences::None;
}

void verify(Warblet& board, const std::string& after, bool ready, const std::string& nets) {
  board.loop();
  check(board.connected() == ready, "ready");
  check(!ready || WiFi.active != "obsolete", "no stale join");
  char record[warblet::kSettingsTextMax];
  size_t len = 0;
  check(warblet::board::loadSettings(record, sizeof record, len) && after == record, "saved settings");
  Serial.type("CHIRP?\n");
  board.wait(5);
  check(Serial.out.find(" nets=" + nets + " caps=" + caps + "\r\n") != std::string::npos, "announce");
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 1;
  std::ifstream vectors(argv[1]);
  std::getline(vectors, caps);
  std::string line;
  int pushes = 0, cuts = 0;
  while (std::getline(vectors, line)) {
    std::istringstream in(line);
    std::string stored, push, answer, after, ready, nets, cut;
    for (auto field : {&name, &stored, &push, &answer, &after, &ready, &nets, &cut})
      if (!std::getline(in, *field, '\t')) return 1;
    powerCycle();
    WiFi.flash = "obsolete";  // a driver credential left by the previous library
    check(warblet::board::saveSettings(stored.c_str(), stored.size()), "seed old record");
    Warblet board;
    board.begin();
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
      verify(board, after, ready == "1", nets);
    } else {
      cuts++;
    }
    bool changesWifi = push.find("\"forgetWifi\"") != std::string::npos ||
                       push.find("\"ssid\"") != std::string::npos;
    if (changesWifi && answer == "CHIRP= ok" && cut != "before-commit")
      check(WiFi.flash.empty(), "old driver credentials removed before commit");
    powerCycle();
    Warblet restarted;
    restarted.begin();
    verify(restarted, after, ready == "1", nets);
    if (changesWifi && answer == "CHIRP= ok" && cut != "before-commit")
      check(WiFi.flash.empty(), "joining leaves no driver credentials");
  }
  name = "driver failure";
  powerCycle();
  std::string before = Preferences::store()["warblet/settings"];
  WiFi.eraseFails = true;
  Warblet board;
  board.begin();
  Serial.type("CHIRP+ {\"forgetWifi\":true}\n");
  board.wait(10);
  check(Serial.out.find("CHIRP= err store-failed") != std::string::npos &&
        Preferences::store()["warblet/settings"] == before, "erase failure refuses save");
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
  printf("v1.10: %d pushes, %d cuts, %d failures\n", pushes, cuts, failures);
  return failures || pushes < 20 || cuts != 9;
}
