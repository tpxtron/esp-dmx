#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "chase_json.h"

// Saved custom chases, one file each. Ids are the slots 1..MAX_CHASES.
namespace Chases {

bool load(uint16_t id, fx::Chase &out);

// id 0 creates a new chase. Returns the id, or 0 with errorOut set.
uint16_t save(uint16_t id, const fx::Chase &chase, String &errorOut);

bool remove(uint16_t id);

// Appends {id, name, speedMs} per saved chase.
void list(JsonArray out);

} // namespace Chases
