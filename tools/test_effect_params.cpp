// Host self-test: c++ -std=c++17 -Wall -Iinclude -I.pio/libdeps/esp32-c3-supermini/ArduinoJson/src tools/test_effect_params.cpp -o "$TMPDIR/fxptest" && "$TMPDIR/fxptest"
#include <assert.h>
#include <stdio.h>
#include <string>
#include "chase_json.h"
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
  assert(!apply(R"({"effect":"custom","chase":3})", p, running));
  assert(p.effect == Effect::Custom && p.chase == 3);
  assert(apply(R"({"chase":-1})", p, running) && apply(R"({"chase":"1"})", p, running) && p.chase == 3);

  Chase chase;
  auto read = [&](const std::string &json) {
    JsonDocument d;
    assert(!deserializeJson(d, json));
    return parseChase(d.as<JsonVariantConst>(), chase);
  };
  const char *good = R"({"name":"Party","speedMs":500,"fixtures":[1,2],"steps":[{"fadeMs":0,"colors":["#FF000000","#0000FF"]},{"fadeMs":500,"colors":["#00000000","#00000000"]}]})";
  assert(!read(good));
  assert(chase.name == "Party" && chase.speedMs == 500 && chase.fixtures[1] == 2 && chase.steps.size() == 2);
  assert(chase.steps[1].fadeMs == 500 && chase.steps[0].colors[1].b == 255);

  JsonDocument saved;
  chaseToJson(chase, saved.to<JsonObject>());
  Chase again;
  assert(!parseChase(saved.as<JsonVariantConst>(), again) && again.name == "Party" && again.steps.size() == 2);
  assert(again.steps[0].colors[1].b == 255 && again.fixtures == chase.fixtures);

  auto with = [&](const char *name, int speed, const std::string &fixtures, const std::string &steps) {
    return std::string("{\"name\":\"") + name + "\",\"speedMs\":" + std::to_string(speed) +
           ",\"fixtures\":" + fixtures + ",\"steps\":" + steps + "}";
  };
  auto repeat = [](const std::string &item, int n) {
    std::string out = "[";
    for (int i = 0; i < n; i++) out += (i ? "," : "") + item;
    return out + "]";
  };
  const std::string step = R"({"fadeMs":0,"colors":["#FF0000"]})";
  assert(!read(with("a", 100, "[1]", repeat(step, 32))));
  const std::string badChases[] = {
      with("", 500, "[1]", repeat(step, 1)), with(std::string(65, 'x').c_str(), 500, "[1]", repeat(step, 1)),
      with("a", 99, "[1]", repeat(step, 1)), with("a", 60001, "[1]", repeat(step, 1)),
      with("a", 500, "[0]", repeat(step, 1)), with("a", 500, "[1,2]", repeat(step, 1)),
      with("a", 500, repeat("1", 33), "[]"), with("a", 500, "[1]", "[]"), with("a", 500, "[1]", repeat(step, 33)),
      with("a", 500, "[1]", R"([{"fadeMs":501,"colors":["#FF0000"]}])"),
      with("a", 500, "[1]", R"([{"colors":["#FF0000"]}])"), with("a", 500, "[1]", R"([{"fadeMs":0,"colors":["red"]}])"),
      "[]", "{}",
  };
  for (const std::string &json : badChases) {
    assert(read(json) != nullptr);
    assert(chase.name == "a" && chase.steps.size() == 32);  // untouched
  }
  puts("effect_params: OK");
  return 0;
}
