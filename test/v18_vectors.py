"""Write the CHIRP-PROV v1.8 vectors the library is tested against as plain
lines the C++ tests read, from test/chirp-prov-v1.8.json, the shared vector
file (a byte copy of the one the Warblet demos and the setup page are
tested against; their checks compare the two).

    python test/v18_vectors.py test/chirp-prov-v1.8.json OUT_DIR

OUT_DIR/v18_pushes.txt  stored<TAB>push<TAB>answer<TAB>stores<TAB>after, the pushes of
                        the "token" profile (the library's: it takes a key
                        over USB and sends at Token and Signed)
OUT_DIR/v18_caps.txt    name<TAB>caps, the valid capability objects
"""
import json
import os
import sys

doc = json.load(open(sys.argv[1], encoding="utf-8"))
out = sys.argv[2]
os.makedirs(out, exist_ok=True)
with open(os.path.join(out, "v18_pushes.txt"), "w", encoding="utf-8", newline="\n") as f:
    for v in doc["pushes"]:
        if v["profile"] != "token":
            continue
        stored = json.dumps(v["stored"], separators=(",", ":"), ensure_ascii=False)
        # after: the settings held afterwards, in the order settingsToJson() writes them
        after = json.dumps(v["after"], separators=(",", ":"), ensure_ascii=False)
        # A raw NUL cannot ride in a text line, nor a raw tab in a line split
        # at tabs: <NUL> and <TAB> stand for them, and the test puts the bytes back.
        push = v["push"].replace("\x00", "<NUL>").replace("\t", "<TAB>")
        f.write("\t".join([stored, push, v["answer"], "1" if v["stores"] else "0", after]) + "\n")
with open(os.path.join(out, "v18_caps.txt"), "w", encoding="utf-8", newline="\n") as f:
    for v in doc["caps"]["valid"]:
        f.write(v["name"].replace("\t", " ") + "\t" + v["caps"] + "\n")
print("v18 vectors:", sum(1 for v in doc["pushes"] if v["profile"] == "token"), "pushes,",
      len(doc["caps"]["valid"]), "capability objects")

# v1.10 adds partial settings and interrupted saves. The ESP32 adapter
# test reads these through the actual USB loop and Preferences calls.
doc = json.load(open(os.path.join(os.path.dirname(__file__), "chirp-prov-v1.10.json"), encoding="utf-8"))


def record(settings):
    order = ("ssid", "pass", "aps", "token", "hwid", "host", "key")
    assert not set(settings).difference(order)
    return json.dumps({k: settings[k] for k in order if k in settings}, separators=(",", ":"))


with open(os.path.join(out, "v110.txt"), "w", encoding="utf-8", newline="\n") as f:
    for profile in ("token", "own"):
        f.write(doc["profiles"][profile]["caps"] + "\n")
    for v in doc["pushes"] + doc["recovery"]:
        if v["profile"] not in ("token", "own"):
            continue
        f.write("\t".join([v["name"], v["profile"], record(v["stored"]), v["push"], v.get("answer", "CHIRP= ok"),
                           record(v["after"]), str(int(v["ready"])), str(v["nets"]), v.get("cut", "-")]) + "\n")
