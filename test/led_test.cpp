#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "game_config.h"

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Keep brightness low for the first power-up.
// 15/255 is roughly 6% - safe for a USB-powered first test.
const uint8_t  TEST_BRIGHTNESS = 15;
const uint16_t WALK_MS         = 55;
const uint16_t HOLD_MS         = 900;

void allOff() {
    strip.clear();
    strip.show();
}

void fillAndHold(uint32_t colour, const char *label) {
    Serial.print("Fill: ");
    Serial.println(label);
    strip.fill(colour);
    strip.show();
    delay(HOLD_MS);
    allOff();
    delay(200);
}

void singlePixelWalk() {
    Serial.println("Single-pixel walk (0 -> 71)");
    for (int i = 0; i < NUM_LEDS; i++) {
        strip.clear();
        strip.setPixelColor(i, strip.Color(255, 255, 255));
        strip.show();
        delay(WALK_MS);
    }
    allOff();
}

void threePixelChase() {
    Serial.println("Three-pixel RGB chase");
    for (int step = 0; step < NUM_LEDS; step++) {
        strip.clear();
        strip.setPixelColor((step + 0) % NUM_LEDS, strip.Color(255, 0, 0));
        strip.setPixelColor((step + 24) % NUM_LEDS, strip.Color(0, 255, 0));
        strip.setPixelColor((step + 48) % NUM_LEDS, strip.Color(0, 0, 255));
        strip.show();
        delay(45);
    }
    allOff();
}

void rainbow() {
    Serial.println("Rainbow sweep");
    for (int j = 0; j < 256; j++) {
        for (int i = 0; i < NUM_LEDS; i++) {
            strip.setPixelColor(i, strip.ColorHSV(((i * 256 / NUM_LEDS) + j) & 0xFFFF));
        }
        strip.show();
        delay(12);
    }
    allOff();
}

void setup() {
    Serial.begin(115200);
    delay(400);                     // let the serial monitor attach

    strip.begin();
    strip.setBrightness(TEST_BRIGHTNESS);
    strip.clear();
    strip.show();

    Serial.println();
    Serial.println("==============================");
    Serial.println("  RGB DROP - LED TEST");
    Serial.println("==============================");
    Serial.print("LED pin: ");
    Serial.println(LED_PIN);
    Serial.print("LED count: ");
    Serial.println(NUM_LEDS);
    Serial.print("Brightness: ");
    Serial.println(TEST_BRIGHTNESS);

    delay(1500);                    // dark pause before the first pattern
}

void loop() {
    singlePixelWalk();
    delay(400);

    fillAndHold(strip.Color(255, 0, 0), "RED");
    fillAndHold(strip.Color(0, 255, 0), "GREEN");
    fillAndHold(strip.Color(0, 0, 255), "BLUE");
    fillAndHold(strip.Color(255, 255, 255), "WHITE");

    threePixelChase();
    delay(400);

    rainbow();
    delay(1500);
}