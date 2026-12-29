#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "game_config.h"

// ==========================================
// RGB DROP - GAME ENGINE v2 (collision shots)
// ==========================================

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

const uint32_t RED   = strip.Color(255, 0, 0);
const uint32_t GREEN = strip.Color(0, 255, 0);
const uint32_t BLUE  = strip.Color(0, 0, 255);

// ------------------------------------------
// Shot configuration
// ------------------------------------------
#define MAX_SHOTS        12
#define SHOT_STEP_MS     14      // 72 LEDs x 14 ms = ~1 s full traverse
#define SHOT_START_POS   0

// ------------------------------------------
// Game data
// ------------------------------------------
struct Target {
    int      position;
    uint32_t colour;
    bool     active;
};

Target targets[MAX_TARGETS];

struct Shot {
    int      position;
    uint32_t colour;
    bool     active;
};

Shot shots[MAX_SHOTS];

enum GameState { IDLE, RUNNING, GAME_OVER };
GameState state = IDLE;

int score = 0;
int lives = START_LIVES;
int level = 1;

unsigned long lastMove     = 0;
unsigned long lastShotMove = 0;
unsigned long lastSpawn    = 0;
unsigned long lastRender   = 0;

unsigned long moveInterval  = INITIAL_SPEED;
unsigned long spawnInterval = INITIAL_SPAWN;

// ------------------------------------------
// Buttons (edge-fire + lockout)
// ------------------------------------------
struct Button {
    byte          pin;
    bool          lastRaw;
    unsigned long lockedUntil;
};

Button buttons[3] = {
    {TOUCH_RED,   HIGH, 0},
    {TOUCH_GREEN, HIGH, 0},
    {TOUCH_BLUE,  HIGH, 0},
};

// ------------------------------------------
// Forward declarations
// (Arduino IDE generates these automatically;
//  PlatformIO does not, so declare manually)
// ------------------------------------------
void updateDifficulty();

bool pressed(Button &b) {
    bool reading = digitalRead(b.pin);
    unsigned long now = millis();

    if (reading == LOW && b.lastRaw == HIGH && now >= b.lockedUntil) {
        b.lastRaw = LOW;
        b.lockedUntil = now + 40;
        return true;
    }

    if (reading == HIGH && now >= b.lockedUntil) {
        b.lastRaw = HIGH;
    }

    return false;
}

// ------------------------------------------
// Status helpers
// ------------------------------------------
int countTargets() {
    int count = 0;
    for (int i = 0; i < MAX_TARGETS; i++) {
        if (targets[i].active) count++;
    }
    return count;
}

void printStatus() {
    Serial.print("Score: ");
    Serial.print(score);
    Serial.print(" | Lives: ");
    Serial.print(lives);
    Serial.print(" | Level: ");
    Serial.println(level);
}

// ------------------------------------------
// Start / restart
// ------------------------------------------
void startGame() {
    score = 0;
    lives = START_LIVES;
    level = 1;

    moveInterval  = INITIAL_SPEED;
    spawnInterval = INITIAL_SPAWN;

    for (int i = 0; i < MAX_TARGETS; i++) targets[i].active = false;
    for (int i = 0; i < MAX_SHOTS;   i++) shots[i].active   = false;

    strip.clear();
    strip.show();

    lastMove     = millis();
    lastShotMove = millis();
    lastSpawn    = millis();

    state = RUNNING;

    Serial.println("RGB DROP STARTED!");
    printStatus();
}

// ------------------------------------------
// Target spawning
// ------------------------------------------
uint32_t randomColour() {
    switch (random(0, 3)) {
        case 0:  return RED;
        case 1:  return GREEN;
        default: return BLUE;
    }
}

void spawnTarget() {
    int limit = min(level + 1, MAX_TARGETS);
    if (countTargets() >= limit) return;

    for (int i = 0; i < MAX_TARGETS; i++) {
        if (targets[i].active && targets[i].position >= NUM_LEDS - 4) {
            return;
        }
    }

    for (int i = 0; i < MAX_TARGETS; i++) {
        if (!targets[i].active) {
            targets[i].position = NUM_LEDS - 1;
            targets[i].colour   = randomColour();
            targets[i].active   = true;
            return;
        }
    }
}

// ------------------------------------------
// Shot system
// ------------------------------------------
void spawnShot(uint32_t colour) {
    // Push any occupant at LED 0 up by one so the new shot gets 0
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (shots[i].active && shots[i].position == SHOT_START_POS) {
            shots[i].position++;
            if (shots[i].position >= NUM_LEDS) shots[i].active = false;
            break;
        }
    }

    for (int i = 0; i < MAX_SHOTS; i++) {
        if (!shots[i].active) {
            shots[i].position = SHOT_START_POS;
            shots[i].colour   = colour;
            shots[i].active   = true;
            return;
        }
    }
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

// ------------------------------------------
// Collision detection
// ------------------------------------------
void checkCollisions() {
    bool anyShots = false;
    for (int i = 0; i < MAX_SHOTS; i++) {
        if (shots[i].active) { anyShots = true; break; }
    }
    if (!anyShots) return;

    bool anyTargets = false;
    for (int i = 0; i < MAX_TARGETS; i++) {
        if (targets[i].active) { anyTargets = true; break; }
    }
    if (!anyTargets) return;

    for (int s = 0; s < MAX_SHOTS; s++) {
        if (!shots[s].active) continue;

        for (int t = 0; t < MAX_TARGETS; t++) {
            if (!targets[t].active) continue;

            if (abs(shots[s].position - targets[t].position) <= 1) {
                if (shots[s].colour == targets[t].colour) {
                    shots[s].active   = false;
                    targets[t].active = false;
                    score++;
                    Serial.println("TARGET ELIMINATED!");
                    updateDifficulty();
                    printStatus();
                } else {
                    shots[s].active = false;
                    Serial.println("WRONG COLOUR!");
                }
                break;
            }
        }
    }
}

// ------------------------------------------
// Difficulty
// ------------------------------------------
void updateDifficulty() {
    int newLevel = (score / LEVEL_SCORE) + 1;

    if (newLevel != level) {
        level = newLevel;
        Serial.print("LEVEL UP: ");
        Serial.println(level);
    }

    moveInterval = max(
        (long)MIN_SPEED,
        (long)INITIAL_SPEED - (long)(level - 1) * 18
    );

    spawnInterval = max(
        (long)MIN_SPAWN,
        (long)INITIAL_SPAWN - (long)(level - 1) * 100
    );
}

// ------------------------------------------
// Target movement
// ------------------------------------------
void moveTargets() {
    for (int i = 0; i < MAX_TARGETS; i++) {
        if (!targets[i].active) continue;

        targets[i].position--;

        if (targets[i].position < 0) {
            targets[i].active = false;
            lives--;

            Serial.println("TARGET MISSED!");
            printStatus();

            if (lives <= 0) {
                state = GAME_OVER;
                Serial.println("GAME OVER");
                return;
            }
        }
    }
}

// ------------------------------------------
// Rendering
// ------------------------------------------
void renderGame() {
    strip.clear();

    for (int i = 0; i < MAX_TARGETS; i++) {
        if (!targets[i].active) continue;
        int pos = targets[i].position;
        if (pos >= 0 && pos < NUM_LEDS) {
            strip.setPixelColor(pos, targets[i].colour);
        }
    }

    for (int i = 0; i < MAX_SHOTS; i++) {
        if (!shots[i].active) continue;
        int pos = shots[i].position;
        if (pos >= 0 && pos < NUM_LEDS) {
            strip.setPixelColor(pos, shots[i].colour);
        }
    }

    strip.show();
}

void renderGameOver() {
    static unsigned long previous = 0;
    static bool flash = false;

    if (millis() - previous < 400) return;

    previous = millis();
    flash = !flash;

    strip.fill(flash ? RED : strip.Color(0, 0, 0));
    strip.show();
}

// ------------------------------------------
// Setup
// ------------------------------------------
void setup() {
    Serial.begin(115200);

    pinMode(TOUCH_RED,   INPUT_PULLUP);
    pinMode(TOUCH_GREEN, INPUT_PULLUP);
    pinMode(TOUCH_BLUE,  INPUT_PULLUP);

    strip.begin();
    strip.setBrightness(LED_BRIGHTNESS);
    strip.clear();
    strip.show();

    randomSeed(analogRead(A0));

    Serial.println("==========================");
    Serial.println("      RGB DROP v2");
    Serial.println("      72 LED GAME");
    Serial.println("==========================");
    Serial.println("Press any button to begin.");
}

// ------------------------------------------
// Main loop
// ------------------------------------------
void loop() {
    bool e0 = pressed(buttons[0]);
    bool e1 = pressed(buttons[1]);
    bool e2 = pressed(buttons[2]);

    // IDLE / GAME_OVER: any button starts
    if (state == IDLE || state == GAME_OVER) {
        if (e0 || e1 || e2) {
            startGame();
            return;
        }
        if (state == GAME_OVER) renderGameOver();
        return;
    }

    if (state != RUNNING) return;

    // RUNNING: spawn shots on press
    if (e0) spawnShot(RED);
    if (e1) spawnShot(GREEN);
    if (e2) spawnShot(BLUE);

    unsigned long now = millis();

    if (now - lastShotMove >= SHOT_STEP_MS) {
        lastShotMove = now;
        moveShots();
    }

    // Check before target move — shot gets priority at LED 0
    checkCollisions();

    if (now - lastMove >= moveInterval) {
        lastMove = now;
        moveTargets();
    }

    // Check again after target move — target may have moved into a shot
    checkCollisions();

    if (now - lastSpawn >= spawnInterval) {
        lastSpawn = now;
        spawnTarget();
    }

    if (now - lastRender >= 20) {
        lastRender = now;
        renderGame();
    }
}