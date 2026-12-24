#include "chases.h"

#include <LittleFS.h>

#include "config.h"

namespace Chases {

namespace {

String path(uint16_t id) { return "/chase" + String(id) + ".json"; }

bool exists(uint16_t id) { return id >= 1 && id <= MAX_CHASES && LittleFS.exists(path(id)); }

} // namespace

bool load(uint16_t id, fx::Chase &out) {
  if (!exists(id)) return false;
  File f = LittleFS.open(path(id), "r");
  if (!f) return false;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  return !err && !fx::parseChase(doc.as<JsonVariantConst>(), out);
}

uint16_t save(uint16_t id, const fx::Chase &chase, String &errorOut) {
  if (!id) {
    for (id = 1; id <= MAX_CHASES && exists(id); id++) {}
    if (id > MAX_CHASES) {
      errorOut = "Maximum number of chases reached (" + String(MAX_CHASES) + ")";
      return 0;
    }
  } else if (!exists(id)) {
    errorOut = "Chase not found";
    return 0;
  }

  JsonDocument doc;
  fx::chaseToJson(chase, doc.to<JsonObject>());
  // write-then-rename: a failed or interrupted write keeps the old file
  const String tmp = path(id) + ".tmp";
  File f = LittleFS.open(tmp, "w");
  bool ok = f && serializeJson(doc, f) == measureJson(doc);
  if (f) f.close();
  if (!ok || !LittleFS.rename(tmp, path(id))) {
    LittleFS.remove(tmp);
    errorOut = "Could not write the chase (storage full?)";
    return 0;
  }
  return id;
}

bool remove(uint16_t id) { return exists(id) && LittleFS.remove(path(id)); }

void list(JsonArray out) {
  JsonDocument filter;
  filter["name"] = true;
  filter["speedMs"] = true;
  for (uint16_t id = 1; id <= MAX_CHASES; id++) {
    if (!exists(id)) continue;
    File f = LittleFS.open(path(id), "r");
    if (!f) continue;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f, DeserializationOption::Filter(filter));
    f.close();
    if (err) continue;
    JsonObject o = out.add<JsonObject>();
    o["id"] = id;
    o["name"] = doc["name"];
    o["speedMs"] = doc["speedMs"];
  }
}

} // namespace Chases
