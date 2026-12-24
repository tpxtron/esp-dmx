// Host self-test: c++ -std=c++17 -Wall -Iinclude -I.pio/libdeps/esp32-c3-supermini/ArduinoJson/src tools/test_effect_params.cpp -o "$TMPDIR/fxptest" && "$TMPDIR/fxptest"
#include <assert.h>
#include <stdio.h>
#include <string>
#include "effect_params.h"
using namespace fx;

static const char *apply(const char *json, Params &p, bool &running) {
  JsonDocument doc;
  assert(!deserializeJson(doc, json));
  return applyJson(doc.as<JsonVariantConst>(), p, running);
}

int main() {
  Params p;
  bool running = false;

  assert(!apply(R"({"effect":"rainbow","running":true,"speedMs":100,"brightness":0,"reverse":true,"repeat":1000,"colors":["#01020304"]})", p, running));
  assert(p.effect == Effect::Rainbow && running && p.speedMs == 100 && p.brightness == 0);
  assert(p.reverse && p.repeat == 1000 && p.colorCount == 1 && p.colors[0].w == 4);

  assert(!apply(R"({"brightness":128})", p, running));  // partial update keeps the rest
  assert(p.brightness == 128 && p.effect == Effect::Rainbow && p.speedMs == 100 && running);
  assert(!apply("{}", p, running));

  const char *bad[] = {
      R"({"brightness":999})", R"({"brightness":-1})", R"({"brightness":"5"})", R"({"brightness":1.5})",
      R"({"speedMs":99})", R"({"speedMs":60001})", R"({"repeat":1001})", R"({"running":1})",
      R"({"reverse":"true"})", R"({"effect":"strobe"})", R"({"effect":3})", R"({"colors":[]})",
      R"({"colors":["#FF0000","red"]})", R"({"colors":"#FF0000"})", R"({"colors":[1]})",
      R"({"colors":["#000000","#000000","#000000","#000000","#000000","#000000","#000000","#000000","#000000"]})",
      R"({"running":false,"brightness":999})", "[1]", "5",
  };
  for (const char *json : bad) {
    Params before = p;
    bool wasRunning = running;
    assert(apply(json, p, running) != nullptr);
    assert(memcmp(&before, &p, sizeof(p)) == 0 && running == wasRunning);  // all or nothing
  }

  // what gets saved must load back unchanged
  assert(!apply(R"({"effect":"fade","colors":["#AABBCC","#00000010"]})", p, running));
  JsonDocument doc;
  paramsToJson(p, running, doc.to<JsonObject>());
  Params q;
  bool r2 = false;
  assert(!applyJson(doc.as<JsonVariantConst>(), q, r2));
  assert(q.effect == p.effect && q.speedMs == p.speedMs && q.brightness == p.brightness);
  assert(q.reverse == p.reverse && q.repeat == p.repeat && r2 == running && q.colorCount == 2);
  assert(memcmp(q.colors, p.colors, 2 * sizeof(Color)) == 0);
  puts("effect_params: OK");
  return 0;
}
