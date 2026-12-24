# ESP32 DMX Controller

A small, self-contained **DMX-512 lighting controller** built around a cheap
ESP32-C3 board. No app to install, no cloud account, no internet required:
plug it in, connect to its Wi-Fi, and control your lights from a web page —
just like a real lighting console, but for the price of a coffee.

![Fixtures tab](docs/screenshots/fixtures-tab.png)

## Features

- 🎛️ **Web-based control panel** — served directly by the board, works on
  phone, tablet or laptop, no app required.
- 💡 **Fixture profiles** — name your channels (Red, Green, Pan, Dimmer...)
  once, then patch as many fixtures as you like from the same template,
  exactly like on a professional console.
- ⚡ **Instant response** — slider moves are sent over a WebSocket, not
  regular web requests, so there's no lag between moving a slider and the
  light reacting.
- 🎬 **Presets** — save a look, recall it later with one tap.
- 🌐 **Art-Net input** — control it from lighting software (QLC+, MA,
  Resolume...) over Wi-Fi instead of the sliders, with one toggle.
- 📶 **Always-reachable Wi-Fi hotspot**, plus the option to join your own
  network too.
- 🔄 **Wireless firmware updates** — update it from your browser once it's
  installed somewhere, no cable needed.

## What you need

- An **ESP32-C3 "Super Mini"** board (a few euros online).
- A **TTL-to-RS485 module** with manual DE/RE control — the common,
  cheap kind sold as "MAX485 module". *(Modules advertised as "automatic
  flow control" don't work reliably for DMX — see the note below.)*
- A DMX cable / XLR connector to your lights.

## Wiring

| ESP32-C3 board | RS485 module |
|---|---|
| GPIO4 | DI |
| GPIO5 | RO |
| GPIO6 | DE **+** RE (bridge them together if they're separate pins) |
| 3V3 | VCC |
| GND | GND |

Then from the module to your DMX line: **A → pin 3**, **B → pin 2**,
**GND → pin 1** (standard 5-pin or 3-pin XLR).

> **Tip:** power the RS485 module at 3.3V rather than 5V if it supports
> both — it keeps everything safely within the ESP32's voltage range.

## Installing it

This is a [PlatformIO](https://platformio.org/) project (an extension for
VS Code — install VS Code, then search "PlatformIO" in the Extensions tab).

1. Open this folder in VS Code with PlatformIO installed.
2. Plug the board in over USB.
3. Click **Upload** (or run `pio run -t upload` in the terminal).

That's it — no separate filesystem upload, no configuration file to edit
first, everything needed is baked into the one firmware image.

## Connecting to it

1. On your phone or laptop, look for a Wi-Fi network named
   **`ESP32-DMX-XXXX`** (the last 4 letters/digits are unique to your board).
2. Connect with the password **`dmx12345`**.
3. Open a browser and go to **`http://192.168.4.1`**.

That's the whole setup. This hotspot is always available, so you always
have a way back in even if you also join it to your home network from the
**Wi-Fi** tab (handy so you can control it from any device on the same
network, not just the hotspot).

## Using it

**1. Create a fixture profile** (skip this if you're using one of the
built-in generic ones — Dimmer, RGB, RGBW). A profile is just a name for
each channel your fixture has:

![Profiles tab](docs/screenshots/profiles-tab.png)

**Or install it from the fixture library.** On the Profiles tab, search the
[Open Fixture Library](https://open-fixture-library.org) (MIT), pick a mode
and press **Install**. Color and dimmer channels are named so that the effects
recognize them.

- The search runs in your browser and needs internet access there (it loads
  from cdn.jsdelivr.net). That works when the controller is on your Wi-Fi;
  connected only to its own hotspot you usually have no internet. Then use
  **Or load a JSON file** with a file downloaded earlier (format "Open Fixture
  Library JSON").
- Modes with more than 32 channels don't fit into a profile. The controller
  holds up to 32 profiles.
- Default values are not imported: if a fixture stays dark during an effect,
  open its shutter with the slider.
- Set the fixture itself to the same mode you installed.

**2. Patch a fixture** — pick a profile, give it a name and a start
address, and named sliders appear instantly:

![Fixtures tab](docs/screenshots/fixtures-tab.png)

**3. Save the look as a preset**, so you can recall it instantly later
from the **Presets** tab.

**4. Optional — control it from lighting software instead:** flip on
Art-Net input and point your software at the board's IP address.

![Art-Net tab](docs/screenshots/artnet-tab.png)

## Built-in effects

The **Effects** tab runs light shows on the controller itself, no lighting
software or open browser needed: Static color, Color cycle, Fade, Chase,
Running light and Rainbow. You can set the step time, brightness, direction,
number of repetitions (0 = endless) and up to 8 colors (with a white value
for RGBW fixtures). The settings are saved, and a running effect resumes
after a reboot.

The time and repeat settings mean something different per effect:

| Effect | What it does | Time (ms) is the duration of | One repetition |
|--------|--------------|------------------------------|----------------|
| Static color | all fixtures show the first color | (unused) | never ends |
| Color cycle | all fixtures switch color together | one color | all colors once |
| Fade | all fixtures blend from color to color | one transition | all colors once |
| Chase | each fixture has a palette color, the colors move along | one step | as many steps as colors |
| Running light | one fixture lit at a time, next color each round | one fixture | once over all fixtures |
| Rainbow | color wheel spread across the fixtures, ignores the palette | a full turn of the wheel | one turn |

### Your own chases

On the **Chases** tab you build loops from steps: each step has a color per
fixture and a fade time. The fade blends from the previous step and is part of
the step time (0 = hard switch). Press **Save** or **Save & start**; up to 8
chases with 32 steps each. Every chase keeps its own step time, which you can
still change on the Effects tab while it plays. Brightness, direction and
repeat work as for the other effects.

**Channel names matter.** Effects apply to every patched fixture whose profile
has channels with one of these names (whole name, case doesn't matter):

| Role | Names |
|------|-------|
| Red | Red, R, Rot |
| Green | Green, G, Grün, Gruen |
| Blue | Blue, B, Blau |
| White | White, W, Weiß, Weiss |
| Dimmer | Dimmer, Dim, Master, Intensity |

All other channels (pan, strobe, shutter...) are left alone, so set those with
the sliders. The Effects tab lists what was recognized for each fixture.
Fixtures are ordered by DMX address.

How it interacts with the rest:

- **Stop** keeps the last look; **Blackout** stops and goes dark.
- **Full ON** and recalling a **preset** also stop the effect.
- While an effect runs it overwrites the color and dimmer sliders.
- **Art-Net** wins while packets arrive; the effect takes over again 3 s after
  the last one.

### HTTP API

`GET /api/effect` returns the current settings and the recognized fixtures.
`POST /api/effect` takes any subset of these fields; an invalid value returns
400 and changes nothing.

| Field | Values |
|-------|--------|
| `effect` | `static`, `cycle`, `fade`, `chase`, `running`, `rainbow`, `custom` |
| `chase` | id of a saved chase (for `custom`) |
| `running` | `true` / `false` |
| `speedMs` | 100-60000 |
| `brightness` | 0-255 |
| `reverse` | `true` / `false` |
| `repeat` | 0-1000 (0 = endless) |
| `colors` | 1-8 strings, `#RRGGBB` or `#RRGGBBWW` |

```sh
curl -X POST http://192.168.4.1/api/effect \
  -H 'Content-Type: application/json' \
  -d '{"effect":"chase","speedMs":500,"colors":["#FF0000","#0000FF"],"running":true}'
```

Start a saved chase with `{"effect":"custom","chase":1,"running":true}`;
`GET /api/chases` lists ids and names.

Presets are recalled with `POST /api/presets/recall` and `{"id":1}`. Like the
rest of the web interface, the API has no login.

## Updating the firmware later

Once the board is installed somewhere, you don't need a cable to update it:

- **From the web UI** — open the **Firmware** tab, upload a `.bin` file
  built with `pio run`, done.
- **From PlatformIO** — `pio run -e esp32-c3-supermini-ota -t upload
  --upload-port <device-ip-or-name>.local`

Both are protected by a password (`dmxota123` by default — change it in
`include/config.h` before sharing the board with anyone).

## Troubleshooting

**The board gets uncomfortably hot / the Wi-Fi hotspot doesn't show up:**
some cheap ESP32-C3 boards have an underpowered radio amplifier that runs
hot at full Wi-Fi power. This is already worked around in the firmware by
capping the transmit power — if it's still an issue, try a better USB
cable/power source first.

**Nothing happens on the fixture:** press **Full ON** — if the fixture
still doesn't react, it's very likely a wiring issue (check DMX polarity,
A/B not swapped) or the fixture isn't set to DMX mode / the wrong address.
If Full ON *does* work but your patched fixture doesn't, double check the
address you set matches the one configured on the fixture itself.

## Changing the defaults

All the things you'd want to change before leaving this somewhere
permanently — Wi-Fi hotspot name/password, firmware update password, pin
numbers — live in one place: [`include/config.h`](include/config.h).

## License

MIT — do whatever you like with it.
