#include "buttons.h"
#include "config.h"
#include <Arduino.h>

namespace {
struct Button {
    uint8_t pin;
    Key key;
    bool raw;
    bool stable;
    bool held;
    uint32_t changed;
    uint32_t since;
    uint32_t last;
};

Button buttons[] = {
    {board::up, Key::Up, false, false, false, 0, 0, 0},
    {board::down, Key::Down, false, false, false, 0, 0, 0},
    {board::open, Key::Open, false, false, false, 0, 0, 0},
    {board::back, Key::Back, false, false, false, 0, 0, 0}
};

bool sample(uint8_t pin) {
    return digitalRead(pin) == (board::buttonsActiveLow ? LOW : HIGH);
}
}

bool keyDown(int index) {
    return buttons[index].stable;
}

void beginButtons() {
    for (auto& b : buttons) {
        pinMode(b.pin, board::buttonsActiveLow ? INPUT_PULLUP : INPUT_PULLDOWN);
        b.raw = b.stable = sample(b.pin);
        b.held = b.stable;
    }
}

bool readPress(Key& key) {
    const uint32_t now = millis();
    for (auto& b : buttons) {
        const bool reading = sample(b.pin);
        const bool arrow = b.key == Key::Up || b.key == Key::Down;
        if (reading != b.raw) {
            b.raw = reading;
            b.changed = now;
        }
        if (b.raw != b.stable && now - b.changed >= config.debounce) {
            b.stable = b.raw;
            if (b.stable) {
                b.since = b.last = now;
                b.held = false;
                if (arrow) {
                    key = b.key;
                    return true;
                }
            } else if (!arrow && !b.held) {
                key = b.key;
                return true;
            }
        }
        if (!b.stable || !b.raw || now - b.since < config.hold) continue;
        if (arrow && config.repeat && now - b.last >= config.repeatMs) {
            b.last = now;
            key = b.key;
            return true;
        }
        if (!arrow && !b.held) {
            b.held = true;
            key = b.key == Key::Back ? Key::Home : Key::More;
            return true;
        }
    }
    return false;
}
