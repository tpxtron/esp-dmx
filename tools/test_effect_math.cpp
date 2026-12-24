// Host self-test: c++ -std=c++17 -Wall -Iinclude tools/test_effect_math.cpp -o "$TMPDIR/fxtest" && "$TMPDIR/fxtest"
#include <assert.h>
#include <stdio.h>
#include "effect_math.h"
using namespace fx;

static bool is(Color c, int r, int g, int b, int w = 0) { return c.r == r && c.g == g && c.b == b && c.w == w; }

static Params rgb(Effect e) {
  Params p;
  p.effect = e;
  p.speedMs = 1000;
  return p;  // default palette: red, green, blue
}

int main() {
  assert(roleFromName(" rot ") == Role::Red && roleFromName("GRÜN") == Role::Green);
  assert(roleFromName("Weiß") == Role::White && roleFromName("MASTER") == Role::Dimmer);
  assert(roleFromName("LED 1 R") == Role::None && roleFromName("") == Role::None);
  assert(roleFromName("a very long channel name red") == Role::None);

  Color c;
  assert(parseColor("#01020304", c) && is(c, 1, 2, 3, 4));
  assert(parseColor("#fF0000", c) && is(c, 255, 0, 0));
  assert(!parseColor("#12", c) && !parseColor("#GG0000", c) && !parseColor("FF0000", c));
  assert(!parseColor("#FF00001", c) && !parseColor("", c) && !parseColor(nullptr, c));

  Params p = rgb(Effect::Static);
  assert(is(colorAt(p, 2, 3, 12345), 255, 0, 0));

  p = rgb(Effect::Cycle);
  assert(is(colorAt(p, 0, 3, 0), 255, 0, 0) && is(colorAt(p, 2, 3, 1000), 0, 255, 0));
  p.reverse = true;
  assert(is(colorAt(p, 0, 3, 1000), 0, 0, 255));

  p = rgb(Effect::Fade);
  c = colorAt(p, 0, 1, 500);
  assert(c.r >= 127 && c.r <= 128 && c.g >= 127 && c.g <= 128 && c.b == 0);
  assert(is(colorAt(p, 0, 1, 1000), 0, 255, 0));

  p = rgb(Effect::Chase);
  assert(is(colorAt(p, 0, 3, 0), 255, 0, 0) && is(colorAt(p, 1, 3, 1000), 255, 0, 0));
  p.reverse = true;
  assert(is(colorAt(p, 1, 3, 1000), 255, 0, 0) && is(colorAt(p, 2, 3, 0), 255, 0, 0));

  p = rgb(Effect::Running);
  assert(is(colorAt(p, 0, 3, 0), 255, 0, 0) && is(colorAt(p, 1, 3, 0), 0, 0, 0));
  assert(is(colorAt(p, 0, 3, 1000), 0, 0, 0) && is(colorAt(p, 1, 3, 1000), 255, 0, 0));
  assert(is(colorAt(p, 0, 3, 3000), 0, 255, 0));
  p.reverse = true;
  assert(is(colorAt(p, 2, 3, 0), 255, 0, 0));

  p = rgb(Effect::Rainbow);
  assert(is(colorAt(p, 0, 3, 0), 255, 0, 0) && is(colorAt(p, 1, 3, 0), 0, 255, 0));

  assert(totalMs(rgb(Effect::Cycle), 4) == 0);
  p = rgb(Effect::Static); p.repeat = 5;
  assert(totalMs(p, 4) == 0);
  p = rgb(Effect::Cycle); p.repeat = 2;
  assert(totalMs(p, 4) == 6000);
  p = rgb(Effect::Running); p.repeat = 1;
  assert(totalMs(p, 4) == 4000);
  p = rgb(Effect::Rainbow); p.repeat = 3;
  assert(totalMs(p, 4) == 3000);

  const Effect all[] = {Effect::Static, Effect::Cycle, Effect::Fade, Effect::Chase, Effect::Running, Effect::Rainbow};
  for (Effect e : all) {
    p = rgb(e);
    p.colorCount = 1;
    p.repeat = 1;
    for (uint32_t t = 0; t < 5000; t += 250) {
      c = colorAt(p, 1, 3, t);
      if (e != Effect::Rainbow) assert(is(c, 255, 0, 0) || is(c, 0, 0, 0));
    }
    colorAt(p, 0, 0, 1234);  // no fixtures: must not divide by zero
    totalMs(p, 0);
  }

  const Caps rgbDim{true, true, true, false, true};
  const Caps rgbOnly{true, true, true, false, false};
  const Caps dimOnly{false, false, false, false, true};
  const Caps rgbw{true, true, true, true, false};
  const Color red{255, 0, 0, 0}, warm{200, 100, 0, 100};
  assert(channelValue(Role::Dimmer, red, rgbDim, 128) == 128);
  assert(channelValue(Role::Red, red, rgbDim, 128) == 255);
  assert(channelValue(Role::Red, red, rgbOnly, 128) == 128);
  assert(channelValue(Role::Red, warm, rgbOnly, 255) == 255);
  assert(channelValue(Role::Blue, warm, rgbOnly, 255) == 100);
  assert(channelValue(Role::Red, warm, rgbw, 255) == 200);
  assert(channelValue(Role::White, warm, rgbw, 255) == 100);
  assert(channelValue(Role::Dimmer, warm, dimOnly, 255) == 200);
  assert(channelValue(Role::Dimmer, Color{0, 0, 0, 0}, dimOnly, 255) == 0);
  // custom chase: fade belongs to the step being entered and counts inside the step time
  Chase ch;
  ch.fixtures = {7, 9};
  ch.steps = {{400, {{255, 0, 0, 0}, {0, 0, 255, 0}}}, {0, {{0, 255, 0, 0}, {0, 0, 0, 0}}}, {1000, {{0, 0, 255, 0}, {0, 0, 0, 0}}}};
  auto at = [&](uint32_t t, bool rev = false, uint16_t id = 7) { return chaseColor(ch, id, 1000, rev, t); };
  assert(is(at(0), 255, 0, 0) && is(at(100), 255, 0, 0));  // right after start: no fade
  assert(is(at(0, false, 9), 0, 0, 255));
  assert(is(at(1000), 0, 255, 0));                          // fade 0: hard switch
  c = at(2500);                                             // halfway green -> blue
  assert(c.g >= 127 && c.g <= 128 && c.b >= 127 && c.b <= 128);
  c = at(3200);                                             // last -> first uses step 1's fade (400)
  assert(c.b >= 127 && c.r >= 127);
  assert(is(at(3400), 255, 0, 0));
  assert(is(at(1000, true), 255, 0, 0) || at(1000, true).r > 0);  // reverse: 1 -> 3 fades with step 1's time
  c = at(1200, true);
  assert(c.r >= 127 && c.b >= 127);
  assert(is(at(1500, true), 0, 0, 255));
  assert(is(at(0, false, 8), 0, 0, 0));                     // fixture not in the chase
  c = chaseColor(ch, 7, 100, false, 250);                   // fade longer than the step: cut to it
  assert(c.g >= 127 && c.b >= 127);
  chaseColor(ch, 7, 0, false, 5);                           // no division by zero
  Chase none;
  assert(is(chaseColor(none, 7, 1000, false, 5), 0, 0, 0));
  Chase single;
  single.fixtures = {7};
  single.steps = {{1000, {{9, 9, 9, 9}}}};
  assert(is(chaseColor(single, 7, 1000, false, 5500), 9, 9, 9, 9));
  p = rgb(Effect::Custom); p.repeat = 2;
  assert(totalMs(p, 3) == 6000);
  puts("effect_math: OK");
  return 0;
}
