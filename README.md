# RGB DROP

A 72-LED NeoPixel arcade game for the Arduino Nano ATmega328P. Targets fall from one end of the strip; press the matching colour button to fire a shot and destroy them before they reach the bottom. Lose all three lives and the strip celebrates New Year with fireworks before you can restart.

## Features

- **72 NeoPixel LED strip** as the playfield
- **Three colour buttons** (Red / Green / Blue) — press to fire projectiles
- **Collision-based shooting** — shots travel up the strip and destroy matching-colour targets
- **Progressive difficulty** — targets fall faster and spawn more frequently as your score grows
- **New Year celebration** — multi-phase fireworks animation on game over
- **Instant input response** — edge-triggered debounce with 40 ms bounce lockout
- **Portable architecture** — all hardware constants isolated in `game_config.h`

## Hardware

- Arduino Nano ATmega328P (or compatible)
- WS2812B / NeoPixel strip — 72 LEDs
- 3 momentary push buttons (or capacitive touch sensors wired to GND)
- Regulated **5V power supply** (≥ 4 A) for the LED strip
- 1000 µF electrolytic capacitor across the LED supply
- 330–470 Ω resistor on the data line
- External USB power for the Nano (or shared 5V rail if the supply is clean)

## Wiring

| Component | Connect to |
|---|---|
| NeoPixel DIN | D6 via 330–470 Ω resistor |
| NeoPixel 5V | External 5V supply (+) |
| NeoPixel GND | External supply (−), **common with Nano GND** |
| Red button | D2 → GND |
| Green button | D3 → GND |
| Blue button | D4 → GND |
| 1000 µF capacitor | Across external 5V / GND (mind polarity) |

No pull-up resistors needed — the firmware enables internal pull-ups.

## Pin assignment

| Pin | Role |
|---|---|
| D2 | Red fire |
| D3 | Green fire |
| D4 | Blue fire |
| D6 | NeoPixel data |
| D7, D8 | Unused (reserved) |

## Build & upload

Requires [PlatformIO](https://platformio.org/) (VS Code extension or CLI).

```bash
# Compile
pio run -e nanoatmega328

# Upload
pio run -e nanoatmega328 -t upload

# Serial monitor
pio device monitor -e nanoatmega328
```

`platformio.ini` is configured for `COM7` — adjust `upload_port` and `monitor_port` for your system.

## Gameplay

1. **Start** — press any of the three buttons.
2. **Shoot** — press a colour button. A shot launches from LED 0 and travels up the strip (~1 s for the full length).
3. **Destroy** — if a shot reaches a target of the **same colour**, both vanish and your score increments.
4. **Penalty** — if a shot hits a target of a different colour, the shot is wasted but the target survives.
5. **Miss** — if a target reaches LED 0, you lose a life.
6. **Game over** — three misses end the game. A celebratory animation plays; press any button to play again.

### Difficulty

- Score 10 → level 2 (faster targets, faster spawns)
- Score 20 → level 3
- Score 30 → level 4
- … capped at `MIN_SPEED` / `MIN_SPAWN` in `game_config.h`

### Celebration phases

On game over, the strip loops through:

1. **Fireworks** (0–12 s) — expanding particle bursts in gold, orange, red, blue, green, magenta, cyan
2. **Sparkle** (12–18 s) — random twinkling pixels
3. **Rainbow** (18–23 s) — full-strip HSV sweep
4. Cycle restarts until a button is pressed

## Configuration

All hardware and gameplay constants live in `include/game_config.h`:

```cpp
#define LED_PIN           6
#define NUM_LEDS          72
#define LED_BRIGHTNESS    55

#define TOUCH_RED         2
#define TOUCH_GREEN       3
#define TOUCH_BLUE        4

#define MAX_TARGETS       7
#define START_LIVES       3

#define INITIAL_SPEED     220   // ms per target step
#define INITIAL_SPAWN     1300  // ms between target spawns
#define MIN_SPEED         65
#define MIN_SPAWN         300
#define LEVEL_SCORE       10
```

Tune these for feel — no other file needs editing.

## Project structure

```
RGB-DROP/
├── platformio.ini
├── include/
│   └── game_config.h
├── src/
│   └── main.cpp            ← game engine
└── extras/                 ← test sketches (not compiled by default)
    ├── led_test.cpp        ← LED strip walk / colour order test
    ├── input_test.cpp      ← raw digital reads (sensor polarity check)
    ├── button_test.cpp     ← 3-button shot test (no game logic)
    └── sensor_diag.cpp     ← edge-diagnostic for capacitive sensors
```

The sketches in `extras/` are development tools. To run one, copy it to `src/` (with `main.cpp` temporarily moved out) or add a `build_src_filter` entry.

## Roadmap

- [ ] Independent target speeds (some fall faster than others)
- [ ] Combo scoring — consecutive correct shots give bonus points
- [ ] Level-up visual indicator (full-strip flash)
- [ ] "2025" pixel text at game over
- [ ] Sound effects (piezo buzzer)
- [ ] High score persistence (EEPROM)
- [ ] Raspberry Pi Pico port

## License

MIT — see [LICENSE](LICENSE).

## Acknowledgements

- [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) library
- PlatformIO community

---

*RGB DROP — 72 LEDs, 3 colours, one shot. Happy New Year!*
