#include "menu.h"

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <stdio.h>

#include "board_config.h"
#include "services/registry.h"

namespace {
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(
    U8G2_R0, U8X8_PIN_NONE, board::scl, board::sda);

constexpr size_t visibleRows = 4;
size_t selected = 0;
size_t firstVisible = 0;
bool serviceOpen = false;

void draw() {
    display.clearBuffer();
    display.setDrawColor(1);
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(1, 8, "esp32-net-scanner");
    display.drawHLine(0, 10, 128);

    if (serviceOpen) {
        display.drawStr(2, 25, services[selected].label);
        display.drawStr(2, 40, "[ empty ]");
        display.drawStr(2, 62, "* back");
    } else {
        char position[16];
        snprintf(position, sizeof(position), "%u/%u",
                 static_cast<unsigned>(selected + 1),
                 static_cast<unsigned>(serviceCount));
        display.drawStr(128 - display.getStrWidth(position), 8, position);

        for (size_t row = 0; row < visibleRows && firstVisible + row < serviceCount; ++row) {
            const size_t index = firstVisible + row;
            const uint8_t top = 12 + 10 * row;

            if (index == selected) {
                display.drawBox(0, top, 128, 10);
                display.setDrawColor(0);
                display.drawStr(2, top + 8, ">");
            }

            display.drawStr(12, top + 8, services[index].label);
            display.setDrawColor(1);
        }

        display.drawStr(2, 62, "^v move   # open");
    }

    display.drawHLine(0, 53, 128);
    display.sendBuffer();
}
}

bool beginMenu() {
    if (!Wire.begin(board::sda, board::scl, board::i2cHz)) {
        Serial.println("I2C init failed");
        return false;
    }

    const uint8_t addresses[] = {0x3C, 0x3D};

    for (uint8_t address : addresses) {
        Wire.beginTransmission(address);

        if (Wire.endTransmission() == 0) {
            display.setBusClock(board::i2cHz);
            // U8g2 принимает адрес I2C, сдвинутый на один бит влево.
            display.setI2CAddress(address << 1);
            display.begin();
            display.setFontMode(1);
            Serial.printf("OLED I2C ACK at 0x%02X\n", address);
            draw();
            return true;
        }
    }

    Serial.println("No OLED ACK at 0x3C or 0x3D. Check 3V3, GND, SDA, SCL.");
    return false;
}

void handleKey(Key key) {
    if (serviceOpen) {
        if (key == Key::Back) {
            serviceOpen = false;
            draw();
        }
        return;
    }

    switch (key) {
        case Key::Up:
            selected = selected == 0 ? serviceCount - 1 : selected - 1;
            break;

        case Key::Down:
            selected = (selected + 1) % serviceCount;
            break;

        case Key::Open:
            serviceOpen = true;
            draw();
            services[selected].run();
            return;

        case Key::Back:
            return;
    }

    if (selected < firstVisible) {
        firstVisible = selected;
    } else if (selected >= firstVisible + visibleRows) {
        firstVisible = selected + 1 - visibleRows;
    }

    draw();
}