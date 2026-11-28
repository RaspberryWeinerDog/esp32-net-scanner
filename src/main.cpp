#include <Arduino.h>

#include "buttons.h"
#include "menu.h"

namespace {
bool menuReady = false;
}

void setup() {
    Serial.begin(115200);
    beginButtons();
    menuReady = beginMenu();
}

void loop() {
    Key key;
    if (readPress(key) && menuReady) {
        handleKey(key);
    }
    delay(1);
}