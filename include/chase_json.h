#pragma once

// JSON <-> custom chase, used for /api/chases and the chase files.

#include <ArduinoJson.h>
#include <utility>

#include "effect_params.h"

namespace fx {

constexpr size_t NAME_MAX_BYTES = 64;  // 32 characters, with room for umlauts
constexpr size_t MAX_CHASE_FIXTURES = 32;

// Returns nullptr on success; otherwise an error message and `out` is unchanged.
inline const char *parseChase(JsonVariantConst in, Chase &out) {
  Chase chase;
  const char *name = in["name"] | "";
  chase.name = name;
  if (chase.name.empty() || chase.name.size() > NAME_MAX_BYTES) return "name must be 1-32 characters";

  JsonVariantConst speed = in["speedMs"];
  if (!speed.is<uint32_t>() || speed.as<uint32_t>() < SPEED_MIN_MS || speed.as<uint32_t>() > SPEED_MAX_MS)
    return "speedMs must be 100-60000";
  chase.speedMs = speed.as<uint32_t>();

  JsonArrayConst fixtures = in["fixtures"].as<JsonArrayConst>();
  if (fixtures.isNull() || fixtures.size() > MAX_CHASE_FIXTURES) return "fixtures must list up to 32 fixture ids";
  for (JsonVariantConst id : fixtures) {
    if (!id.is<uint16_t>() || !id.as<uint16_t>()) return "fixtures must list up to 32 fixture ids";
    chase.fixtures.push_back(id.as<uint16_t>());
  }

  JsonArrayConst steps = in["steps"].as<JsonArrayConst>();
  if (steps.size() < 1 || steps.size() > MAX_STEPS) return "a chase needs 1-32 steps";
  for (JsonVariantConst s : steps) {
    Step step;
    JsonVariantConst fade = s["fadeMs"];
    if (!fade.is<uint32_t>() || fade.as<uint32_t>() > chase.speedMs) return "fadeMs must be 0 up to the step time";
    step.fadeMs = fade.as<uint32_t>();
    JsonArrayConst colors = s["colors"].as<JsonArrayConst>();
    if (colors.isNull() || colors.size() != chase.fixtures.size()) return "each step needs one color per fixture";
    for (JsonVariantConst c : colors) {
      Color color;
      if (!parseColor(c.as<const char *>(), color)) return "colors must be #RRGGBB or #RRGGBBWW";
      step.colors.push_back(color);
    }
    chase.steps.push_back(std::move(step));
  }

  out = std::move(chase);
  return nullptr;
}

inline void chaseToJson(const Chase &chase, JsonObject out) {
  out["name"] = chase.name.c_str();
  out["speedMs"] = chase.speedMs;
  JsonArray fixtures = out["fixtures"].to<JsonArray>();
  for (uint16_t id : chase.fixtures) fixtures.add(id);
  JsonArray steps = out["steps"].to<JsonArray>();
  for (const Step &step : chase.steps) {
    JsonObject o = steps.add<JsonObject>();
    o["fadeMs"] = step.fadeMs;
    JsonArray colors = o["colors"].to<JsonArray>();
    for (const Color &c : step.colors) {
      char buf[10];
      snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", c.r, c.g, c.b, c.w);
      colors.add(buf);
    }
  }
}

}  // namespace fx
