#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "game_config.h"

// ==========================================
// RGB DROP - SHOT TEST
// Press button -> shot spawns at LED 0
// Shot travels 0 -> 71 in ~1 second
// Multiple presses -> shots follow in order
// ==========================================

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// --- Shot configuration ---
#define MAX_SHOTS        12
#define SHOT_STEP_MS     14        // 72 LEDs x 14 ms = ~1 second traverse
#define SHOT_START_POS   0

struct Shot {
    int       position;
    uint32_t  colour;
    bool      active;
};

Shot shots[MAX_SHOTS];

// --- Button configuration ---
struct Button {
    const char    *name;
    byte           pin;
    uint32_t       colour;
    bool           lastRaw;
    unsigned long  lockedUntil;
    unsigned long  pressCount;
};

Button buttons[] = {
    {"RED   (D2)", TOUCH_RED,   strip.Color(255,   0,   0), HIGH, 0, 0},
    {"GREEN (D3)", TOUCH_GREEN, strip.Color(  0, 255,   0), HIGH, 0, 0},
    {"BLUE  (D4)", TOUCH_BLUE,  strip.Color(  0,   0, 255), HIGH, 0, 0},
};

const int N_BUTTONS = sizeof(buttons) / sizeof(buttons[0]);
unsigned long lastStep = 0;

// ------------------------------------------
// Edge-fire debounced press (instant response)
// ------------------------------------------
bool pressed(Button &b) {
    bool reading = digitalRead(b.pin);
    unsigned long now = millis();

    if (reading == LOW && b.lastRaw == HIGH && now >= b.lockedUntil) {
        b.lastRaw = LOW;
        b.lockedUntil = now + 40;   // lock out bounce for 40 ms
        return true;
    }

    if (reading == HIGH && now >= b.lockedUntil) {
        b.lastRaw = HIGH;
    }

    return false;
}

// ------------------------------------------
// Shot system
// ------------------------------------------
void spawnShot(uint32_t colour) {
    // If LED 0 is occupied, nudge that occupant up by 1 so the
    // new shot gets LED 0 to itself. This keeps rapid presses
    // visually separated instead of stacking on top of each other.
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (shots[i].active && shots[i].position == SHOT_START_POS) {
            shots[i].position++;
            if (shots[i].position >= NUM_LEDS) {
                shots[i].active = false;
            }
            break;
        }
    }

    // Spawn into the first free slot
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (!shots[i].active) {
            shots[i].position = SHOT_START_POS;
            shots[i].colour   = colour;
            shots[i].active   = true;
            return;
        }
    }
    // No free slot — drop this shot (won't happen at 1 sec traverse)
}

void moveShots() {
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (!shots[i].active) continue;

        shots[i].position++;

        if (shots[i].position >= NUM_LEDS) {
            shots[i].active = false;
        }
    }
}

void renderShots() {
    strip.clear();

    for (int i = 0; i < MAX_SHOTS; i++) {
        if (shots[i].active &&
            shots[i].position >= 0 &&
            shots[i].position < NUM_LEDS) {
            strip.setPixelColor(shots[i].position, shots[i].colour);
        }
    }

    strip.show();
}

// ------------------------------------------
void setup() {
    Serial.begin(115200);
    delay(300);

    for (int i = 0; i < N_BUTTONS; i++) {
        pinMode(buttons[i].pin, INPUT_PULLUP);
    }

    for (int i = 0; i < MAX_SHOTS; i++) {
        shots[i].active = false;
    }

    strip.begin();
    strip.setBrightness(20);
    strip.clear();
    strip.show();

    Serial.println();
    Serial.println("==============================");
    Serial.println("  RGB DROP - SHOT TEST");
    Serial.println("==============================");
    Serial.println("Idle states (all should be HIGH):");
    for (int i = 0; i < N_BUTTONS; i++) {
        bool v = digitalRead(buttons[i].pin);
        buttons[i].lastRaw = v;
        Serial.print("  ");
        Serial.print(buttons[i].name);
        Serial.print(" = ");
        Serial.println(v ? "HIGH" : "LOW  <-- check wiring");
    }
    Serial.println("--------------------------------");
    Serial.println("Press a button -> shot spawns at LED 0.");
    Serial.println("Shot travels 0 -> 71 in ~1 second.");
    Serial.println("Press again -> new shot follows the first.");
}

void loop() {
    // Button poll — instant shot on press
    for (int i = 0; i < N_BUTTONS; i++) {
        if (pressed(buttons[i])) {
            buttons[i].pressCount++;

            Serial.print("[");
            Serial.print(millis());
            Serial.print(" ms] ");
            Serial.print(buttons[i].name);
            Serial.print("  press #");
            Serial.println(buttons[i].pressCount);

            spawnShot(buttons[i].colour);
            renderShots();          // show the new shot immediately
        }
    }

    // Advance all shots one LED every SHOT_STEP_MS
    unsigned long now = millis();
    if (now - lastStep >= SHOT_STEP_MS) {
        lastStep = now;
        moveShots();
        renderShots();
    }
}