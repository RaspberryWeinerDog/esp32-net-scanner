#include <Arduino.h>
#include "config.h"
#include "buttons.h"
#include "menu.h"
#include "services/registry.h"

void setup() {
    Serial.begin(115200);
    loadConfig();
    beginButtons();
    wifiService::begin();
    ui::beginMenu();
}

void loop() {
    tickServices();
    ui::update();
    delay(2);
}
