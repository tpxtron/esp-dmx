#pragma once

// Pure effect calculation, no Arduino dependencies so it can be tested on the
// host (tools/test_effect_math.cpp).

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

namespace fx {

enum class Effect : uint8_t { Static, Cycle, Fade, Chase, Running, Rainbow, Custom };
enum class Role : uint8_t { None, Red, Green, Blue, White, Dimmer };

struct Color { uint8_t r, g, b, w; };
struct Caps { bool r, g, b, w, dimmer; };

constexpr int MAX_COLORS = 8;

struct Params {
  Effect effect = Effect::Static;
  uint32_t speedMs = 1000;
  uint8_t brightness = 255;
  bool reverse = false;
  uint16_t repeat = 0;  // 0 = endless
  uint16_t chase = 0;   // custom chase to play, 0 = none
  uint8_t colorCount = 3;
  Color colors[MAX_COLORS] = {{255, 0, 0, 0}, {0, 255, 0, 0}, {0, 0, 255, 0}};
};

constexpr int MAX_STEPS = 32;

// A user-defined chase; step colors are in the order of `fixtures`.
struct Step { uint32_t fadeMs; std::vector<Color> colors; };
struct Chase {
  std::string name;
  uint32_t speedMs = 1000;  // duration of one step
  std::vector<uint16_t> fixtures;
  std::vector<Step> steps;
};

// Matches the whole channel name, ignoring case and surrounding spaces.
inline Role roleFromName(const char *name) {
  while (*name == ' ') name++;
  char s[16];
  size_t len = strlen(name);
  while (len && name[len - 1] == ' ') len--;
  if (len >= sizeof(s)) return Role::None;
  for (size_t i = 0; i < len; i++) {
    char c = name[i];
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    // UTF-8 "Ü" (C3 9C) -> "ü" (C3 BC)
    if (i > 0 && name[i - 1] == '\xC3' && c == '\x9C') c = '\xBC';
    s[i] = c;
  }
  s[len] = 0;

  static const struct { const char *name; Role role; } kNames[] = {
      {"red", Role::Red},       {"r", Role::Red},        {"rot", Role::Red},
      {"green", Role::Green},   {"g", Role::Green},      {"grün", Role::Green},  {"gruen", Role::Green},
      {"blue", Role::Blue},     {"b", Role::Blue},       {"blau", Role::Blue},
      {"white", Role::White},   {"w", Role::White},      {"weiß", Role::White},  {"weiss", Role::White},
      {"dimmer", Role::Dimmer}, {"dim", Role::Dimmer},   {"master", Role::Dimmer}, {"intensity", Role::Dimmer},
  };
  for (const auto &n : kNames) {
    if (strcmp(s, n.name) == 0) return n.role;
  }
  return Role::None;
}

// "#RRGGBB" or "#RRGGBBWW".
inline bool parseColor(const char *text, Color &out) {
  if (!text || text[0] != '#') return false;
  size_t len = strlen(text + 1);
  if (len != 6 && len != 8) return false;
  if (strspn(text + 1, "0123456789abcdefABCDEF") != len) return false;
  unsigned long v = strtoul(text + 1, nullptr, 16);
  if (len == 6) v <<= 8;
  out = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)};
  return true;
}

// hue 0..1535, full saturation; 0 = red, 512 = green, 1024 = blue.
inline Color hueColor(uint32_t hue) {
  uint8_t f = hue % 256, inv = 255 - f;
  switch (hue / 256 % 6) {
    case 0: return {255, f, 0, 0};
    case 1: return {inv, 255, 0, 0};
    case 2: return {0, 255, f, 0};
    case 3: return {0, inv, 255, 0};
    case 4: return {f, 0, 255, 0};
    default: return {255, 0, inv, 0};
  }
}

inline Color mix(Color a, Color b, uint32_t t, uint32_t duration) {
  auto ch = [&](uint8_t x, uint8_t y) { return uint8_t((x * (duration - t) + y * t) / duration); };
  return {ch(a.r, b.r), ch(a.g, b.g), ch(a.b, b.b), ch(a.w, b.w)};
}

// Color of fixture `index` of `count` (ordered by DMX address), before brightness.
inline Color colorAt(const Params &p, uint16_t index, uint16_t count, uint32_t elapsedMs) {
  const Color off{0, 0, 0, 0};
  if (index >= count) return off;
  const uint32_t speed = p.speedMs ? p.speedMs : 1;
  const uint32_t n = p.colorCount ? p.colorCount : 1;
  const uint32_t step = elapsedMs / speed;
  const uint32_t t = elapsedMs % speed;
  const uint32_t i = p.reverse ? count - 1u - index : index;
  // cycle/fade: reverse runs through the palette backwards
  auto pal = [&](uint32_t k) { return p.colors[p.reverse ? (n - k % n) % n : k % n]; };

  switch (p.effect) {
    case Effect::Static: return p.colors[0];
    case Effect::Cycle: return pal(step);
    case Effect::Fade: return mix(pal(step), pal(step + 1), t, speed);
    case Effect::Chase: return p.colors[(step % n + n - i % n) % n];
    case Effect::Running: return i == step % count ? p.colors[step / count % n] : off;
    case Effect::Rainbow: return hueColor((i * 1536 / count + 1536 - t * 1536 / speed) % 1536);
    case Effect::Custom: break;  // see chaseColor()
  }
  return off;
}

// Custom chase: each step fades in from the previous one, then holds.
inline Color chaseColor(const Chase &chase, uint16_t fixtureId, uint32_t speedMs, bool reverse, uint32_t elapsedMs) {
  const Color off{0, 0, 0, 0};
  const uint32_t n = chase.steps.size();
  size_t column = 0;
  while (column < chase.fixtures.size() && chase.fixtures[column] != fixtureId) column++;
  if (!n || column == chase.fixtures.size()) return off;

  const uint32_t speed = speedMs ? speedMs : 1;
  const uint32_t k = elapsedMs / speed, t = elapsedMs % speed;
  const uint32_t current = reverse ? (n - k % n) % n : k % n;
  const uint32_t previous = reverse ? (current + 1) % n : (current + n - 1) % n;
  const Color to = chase.steps[current].colors[column];
  // the fade belongs to the pair of steps, so it stays with it when reversed
  uint32_t fade = chase.steps[reverse ? previous : current].fadeMs;
  if (fade > speed) fade = speed;
  if (!k || t >= fade) return to;
  return mix(chase.steps[previous].colors[column], to, t, fade);
}

// Total run time for a finite effect; 0 = never ends.
// `count` is the number of fixtures, for Effect::Custom the number of steps.
inline uint32_t totalMs(const Params &p, uint16_t count) {
  uint32_t steps = 1;  // rainbow: one revolution
  switch (p.effect) {
    case Effect::Static: return 0;
    case Effect::Running:
    case Effect::Custom: steps = count; break;
    case Effect::Rainbow: break;
    default: steps = p.colorCount; break;
  }
  return steps * p.speedMs * p.repeat;
}

inline uint8_t channelValue(Role role, Color c, const Caps &caps, uint8_t brightness) {
  if (role == Role::None) return 0;
  if (role == Role::Dimmer) {
    if (caps.r || caps.g || caps.b || caps.w) return brightness;
    uint8_t max = c.r;
    if (c.g > max) max = c.g;
    if (c.b > max) max = c.b;
    if (c.w > max) max = c.w;
    return max * brightness / 255;
  }
  int v = role == Role::Red ? c.r : role == Role::Green ? c.g : role == Role::Blue ? c.b : c.w;
  if (!caps.w && role != Role::White) v += c.w;  // no white emitter: fold white into RGB
  if (v > 255) v = 255;
  if (!caps.dimmer) v = v * brightness / 255;
  return v;
}

}  // namespace fx
