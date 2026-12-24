#include "effects.h"

#include <LittleFS.h>
#include <vector>

#include "artnet_receiver.h"
#include "chases.h"
#include "config.h"
#include "dmx_controller.h"
#include "effect_params.h"
#include "storage.h"

namespace Effects {

namespace {

// Private copy of the patch so the DMX task never touches Storage's vectors,
// which the web server task modifies.
struct PatchFixture {
  uint16_t id;
  String name;
  uint16_t address;
  std::vector<fx::Role> roles;  // one per channel
  fx::Caps caps;
  bool recognized;  // at least one channel has a role
};

SemaphoreHandle_t g_mutex = nullptr;
std::vector<PatchFixture> g_patch;  // sorted by DMX address
uint16_t g_count = 0;               // recognized fixtures
fx::Chase g_chase;                  // loaded copy of the selected chase
uint16_t g_chaseId = 0;             // 0 = nothing loaded
fx::Params g_params;
bool g_running = false;
uint32_t g_startMs = 0;
bool g_dirty = false;
uint32_t g_dirtyMs = 0;
volatile bool g_outputChanged = false;

struct Lock {
  Lock() { xSemaphoreTake(g_mutex, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(g_mutex); }
};

void markDirty() {
  g_dirty = true;
  g_dirtyMs = millis();
}

bool artnetActive() {
  uint32_t last = ArtnetReceiver::lastPacketMs();
  return ArtnetReceiver::enabled() && last && millis() - last < ARTNET_HOLD_MS;
}

void load() {
  File f = LittleFS.open(EFFECT_FILE, "r");
  if (!f) return;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (!err) fx::applyJson(doc.as<JsonVariantConst>(), g_params, g_running);
}

void writeChannel(uint16_t channel, uint8_t value) {
  if (DmxController::getChannel(channel) == value) return;
  DmxController::setChannel(channel, value);
  g_outputChanged = true;
}

} // namespace

void begin() {
  g_mutex = xSemaphoreCreateMutex();
  if (LittleFS.exists(EFFECT_FILE)) load();
  if (Chases::load(g_params.chase, g_chase)) g_chaseId = g_params.chase;
  if (g_params.effect == fx::Effect::Custom && !g_chaseId) g_running = false;
  refreshPatch();
  g_startMs = millis();
}

void refreshPatch() {
  std::vector<PatchFixture> patch;
  uint16_t count = 0;
  for (const Fixture &src : Storage::fixtures()) {
    const FixtureProfile *profile = Storage::findProfile(src.profileId);
    if (!profile) continue;
    PatchFixture f{src.id, src.name, src.address, {}, {}, false};
    for (const String &channel : profile->channelNames) {
      fx::Role role = fx::roleFromName(channel.c_str());
      f.roles.push_back(role);
      f.recognized |= role != fx::Role::None;
      f.caps.r |= role == fx::Role::Red;
      f.caps.g |= role == fx::Role::Green;
      f.caps.b |= role == fx::Role::Blue;
      f.caps.w |= role == fx::Role::White;
      f.caps.dimmer |= role == fx::Role::Dimmer;
    }
    if (f.recognized) count++;
    auto pos = patch.begin();
    while (pos != patch.end() && pos->address < f.address) ++pos;
    patch.insert(pos, f);
  }

  Lock lock;
  // Darken what the engine was driving, so a moved or deleted fixture does not
  // stay lit; the next tick() writes the new patch.
  if (g_running && !artnetActive()) {
    for (const PatchFixture &f : g_patch) {
      for (size_t i = 0; i < f.roles.size(); i++) {
        if (f.roles[i] != fx::Role::None) writeChannel(f.address + i, 0);
      }
    }
  }
  g_patch.swap(patch);
  g_count = count;
}

void tick() {
  Lock lock;
  if (!g_running || artnetActive()) return;

  uint32_t elapsed = millis() - g_startMs;
  const bool custom = g_params.effect == fx::Effect::Custom;
  uint32_t total = fx::totalMs(g_params, custom ? g_chase.steps.size() : g_count);
  if (total && elapsed >= total) {  // repetitions done: render the last frame and stop
    elapsed = total - 1;
    g_running = false;
    markDirty();
  }

  uint16_t index = 0;
  for (const PatchFixture &f : g_patch) {
    if (!f.recognized) continue;
    fx::Color color = custom ? fx::chaseColor(g_chase, f.id, g_params.speedMs, g_params.reverse, elapsed)
                             : fx::colorAt(g_params, index++, g_count, elapsed);
    for (size_t i = 0; i < f.roles.size(); i++) {
      if (f.roles[i] == fx::Role::None) continue;
      writeChannel(f.address + i, fx::channelValue(f.roles[i], color, f.caps, g_params.brightness));
    }
  }
}

bool consumeDirty() {
  if (!g_outputChanged) return false;
  g_outputChanged = false;
  return true;
}

void stop() {
  Lock lock;
  if (!g_running) return;
  g_running = false;
  markDirty();
}

bool apply(JsonVariantConst in, String &errorOut) {
  fx::Params params, old;
  bool running, wasRunning;
  {
    Lock lock;
    params = old = g_params;
    running = wasRunning = g_running;
  }
  const char *error = fx::applyJson(in, params, running);
  if (error) {
    errorOut = error;
    return false;
  }

  // Read the chase file without the lock, so the DMX task never waits for flash.
  const bool custom = params.effect == fx::Effect::Custom;
  const bool selected = !in["chase"].isNull();
  const bool toCustom = custom && old.effect != fx::Effect::Custom;
  fx::Chase chase;
  bool loaded = false;
  if (selected || toCustom || (custom && running && !wasRunning)) loaded = Chases::load(params.chase, chase);
  if (selected && params.chase && !loaded) {
    errorOut = "Chase not found";
    return false;
  }
  if (custom && running && !(params.chase && (loaded || params.chase == g_chaseId))) {
    errorOut = "Select a chase first";
    return false;
  }
  if (loaded && (selected || toCustom) && in["speedMs"].isNull()) params.speedMs = chase.speedMs;

  Lock lock;
  if (loaded) {
    g_chase = std::move(chase);
    g_chaseId = params.chase;
  }
  if ((running && !g_running) || params.effect != g_params.effect || params.speedMs != g_params.speedMs ||
      params.repeat != g_params.repeat || params.chase != g_params.chase) {
    g_startMs = millis();
  }
  g_params = params;
  g_running = running;
  markDirty();
  return true;
}

void chaseChanged(uint16_t id) {
  if (id != g_chaseId && id != g_params.chase) return;
  fx::Chase chase;
  const bool loaded = Chases::load(id, chase);

  Lock lock;
  const bool custom = g_params.effect == fx::Effect::Custom;
  if (loaded) {
    if (custom && g_params.speedMs != chase.speedMs) {
      g_params.speedMs = chase.speedMs;
      g_startMs = millis();
    }
    g_chase = std::move(chase);
    g_chaseId = id;
  } else {
    g_chase = fx::Chase();
    g_chaseId = 0;
    g_params.chase = 0;
    if (custom) g_running = false;
  }
  markDirty();
}

void toJson(JsonObject out) {
  static const char *const kRoleNames[] = {"", "Red", "Green", "Blue", "White", "Dimmer"};
  Lock lock;
  fx::paramsToJson(g_params, g_running, out);
  JsonArray fixtures = out["fixtures"].to<JsonArray>();
  for (const PatchFixture &f : g_patch) {
    JsonObject o = fixtures.add<JsonObject>();
    o["id"] = f.id;
    o["name"] = f.name;
    JsonArray roles = o["roles"].to<JsonArray>();
    for (fx::Role role : f.roles) {
      if (role != fx::Role::None) roles.add(kRoleNames[static_cast<int>(role)]);
    }
  }
}

void flush() {
  JsonDocument doc;
  {
    Lock lock;
    if (!g_dirty) return;
    g_dirty = false;
    fx::paramsToJson(g_params, g_running, doc.to<JsonObject>());
  }
  // write-then-rename: a power cut leaves the old file intact
  const String tmp = String(EFFECT_FILE) + ".tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) return;
  bool ok = serializeJson(doc, f) > 0;
  f.close();
  if (!ok || !LittleFS.rename(tmp, EFFECT_FILE)) Serial.println("[Effects] Could not save the effect state");
}

void loop() {
  {
    Lock lock;
    if (!g_dirty || millis() - g_dirtyMs < EFFECT_SAVE_DELAY_MS) return;
  }
  flush();
}

} // namespace Effects
