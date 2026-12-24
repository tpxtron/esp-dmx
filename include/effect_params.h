#pragma once

// JSON <-> effect parameters, used for /api/effect and /effect.json.

#include <ArduinoJson.h>
#include <stdio.h>

#include "effect_math.h"

namespace fx {

constexpr uint32_t SPEED_MIN_MS = 100;
constexpr uint32_t SPEED_MAX_MS = 60000;
constexpr uint32_t REPEAT_MAX = 1000;

// Order matches enum Effect.
static const char *const EFFECT_NAMES[] = {"static", "cycle", "fade", "chase", "running", "rainbow", "custom"};

// Applies the fields present in `in`. Returns an error message and changes
// nothing if any of them is invalid.
inline const char *applyJson(JsonVariantConst in, Params &params, bool &running) {
  if (!in.is<JsonObjectConst>()) return "Expected a JSON object";
  Params p = params;
  bool run = running;
  JsonVariantConst v;

  if (!(v = in["effect"]).isNull()) {
    const char *name = v.is<const char *>() ? v.as<const char *>() : "";
    int i = 0;
    while (i < 7 && strcmp(name, EFFECT_NAMES[i]) != 0) i++;
    if (i == 7) return "Unknown effect";
    p.effect = static_cast<Effect>(i);
  }
  if (!(v = in["running"]).isNull()) {
    if (!v.is<bool>()) return "running must be true or false";
    run = v.as<bool>();
  }
  if (!(v = in["reverse"]).isNull()) {
    if (!v.is<bool>()) return "reverse must be true or false";
    p.reverse = v.as<bool>();
  }
  if (!(v = in["speedMs"]).isNull()) {
    if (!v.is<uint32_t>() || v.as<uint32_t>() < SPEED_MIN_MS || v.as<uint32_t>() > SPEED_MAX_MS)
      return "speedMs must be 100-60000";
    p.speedMs = v.as<uint32_t>();
  }
  if (!(v = in["brightness"]).isNull()) {
    if (!v.is<uint8_t>()) return "brightness must be 0-255";
    p.brightness = v.as<uint8_t>();
  }
  if (!(v = in["repeat"]).isNull()) {
    if (!v.is<uint32_t>() || v.as<uint32_t>() > REPEAT_MAX) return "repeat must be 0-1000";
    p.repeat = v.as<uint32_t>();
  }
  if (!(v = in["chase"]).isNull()) {
    if (!v.is<uint16_t>()) return "chase must be a chase id";
    p.chase = v.as<uint16_t>();
  }
  if (!(v = in["colors"]).isNull()) {
    JsonArrayConst list = v.as<JsonArrayConst>();
    if (list.size() < 1 || list.size() > MAX_COLORS) return "colors needs 1-8 entries";
    p.colorCount = 0;
    for (JsonVariantConst c : list) {
      if (!parseColor(c.as<const char *>(), p.colors[p.colorCount++])) return "colors must be #RRGGBB or #RRGGBBWW";
    }
  }

  params = p;
  running = run;
  return nullptr;
}

inline void paramsToJson(const Params &p, bool running, JsonObject out) {
  out["effect"] = EFFECT_NAMES[static_cast<int>(p.effect)];
  out["running"] = running;
  out["speedMs"] = p.speedMs;
  out["brightness"] = p.brightness;
  out["reverse"] = p.reverse;
  out["repeat"] = p.repeat;
  out["chase"] = p.chase;
  JsonArray colors = out["colors"].to<JsonArray>();
  for (int i = 0; i < p.colorCount; i++) {
    const Color &c = p.colors[i];
    char buf[10];
    snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", c.r, c.g, c.b, c.w);
    colors.add(buf);  // char[] is copied by ArduinoJson
  }
}

}  // namespace fx
