#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "game_config.h"

const byte SHOT_BTN = TOUCH_RED;   // D2

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

bool lastRaw = HIGH;
unsigned long lastChange = 0;
bool stable = HIGH;

unsigned long shotFlashUntil = 0;

void fireRed() {
    strip.fill(strip.Color(255, 0, 0));
    strip.show();
    shotFlashUntil = millis() + 120;
    Serial.println("SHOT -> RED");
}

void setup() {
    Serial.begin(115200);
    delay(300);

    pinMode(SHOT_BTN, INPUT_PULLUP);

    strip.begin();
    strip.setBrightness(20);
    strip.clear();
    strip.show();

    Serial.println("==============================");
    Serial.println("  SHOT BUTTON TEST (D2)");
    Serial.println("==============================");
    Serial.println("Press the button to fire RED.");
}

void loop() {
    bool reading = digitalRead(SHOT_BTN);

    if (reading != lastRaw) {
        lastRaw = reading;
        lastChange = millis();
    }

    if (millis() - lastChange >= 35) {
        if (reading != stable) {
            stable = reading;
            if (stable == LOW) {
                fireRed();          // button pressed (to GND)
            }
        }
    }

    if (shotFlashUntil && millis() >= shotFlashUntil) {
        strip.clear();
        strip.show();
        shotFlashUntil = 0;
    }
}