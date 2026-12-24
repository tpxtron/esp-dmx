#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

// Runs the built-in effects. tick() is called by the DMX transmit task; all
// other functions may be called from the web server task or loop().
namespace Effects {

// Loads /effect.json. Call after Storage::begin and before DmxController::begin.
void begin();

// Rebuilds the engine's copy of the patch; call after any profile or fixture change.
void refreshPatch();

// Writes the current effect frame into the DMX buffer.
void tick();

// Stops the effect (last look stays). No effect value is written after it returns.
void stop();

// Partial update; returns false and changes nothing on invalid input.
bool apply(JsonVariantConst in, String &errorOut);

// Current parameters plus the recognized channel roles per fixture.
void toJson(JsonObject out);

// Saves pending changes after a short quiet period; flush() saves immediately.
void loop();
void flush();

} // namespace Effects
