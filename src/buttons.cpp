#include "buttons.h"

#include <Arduino.h>
#include "board_config.h"

namespace {
struct Button {
    uint8_t pin;
    Key key;
    bool lastSample;
    bool stable;
    uint32_t changedAt;
};

Button buttons[] = {
    {board::up,   Key::Up,   false, false, 0},
    {board::down, Key::Down, false, false, 0},
    {board::open, Key::Open, false, false, 0},
    {board::back, Key::Back, false, false, 0},
};

bool pressed(uint8_t pin) {
    return digitalRead(pin) == (board::buttonsActiveLow ? LOW : HIGH);
}
}

void beginButtons() {
    for (Button& button : buttons) {
        pinMode(button.pin, board::buttonsActiveLow ? INPUT_PULLUP : INPUT_PULLDOWN);
        button.lastSample = button.stable = pressed(button.pin);
        button.changedAt = millis();
    }
}

bool readPress(Key& key) {
    const uint32_t now = millis();

    for (Button& button : buttons) {
        const bool sample = pressed(button.pin);

        if (sample != button.lastSample) {
            button.lastSample = sample;
            button.changedAt = now;
        }

        if (sample != button.stable && now - button.changedAt >= board::debounceMs) {
            button.stable = sample;

            if (sample) {
                key = button.key;
                Serial.printf("Key GPIO %u\n", button.pin);
                return true;
            }
        }
    }

    return false;
}