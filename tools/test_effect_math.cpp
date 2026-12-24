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
  puts("effect_math: OK");
  return 0;
}
