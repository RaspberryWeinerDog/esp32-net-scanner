#include "config.h"
#include "menu.h"
#include "services/registry.h"
#include <esp_timer.h>

namespace {
using namespace ui;

void displaySettings() {
    title("Display settings");
    item("Contrast " + String(config.contrast), [](int) {
        config.contrast = config.contrast >= 250 ? 50 : config.contrast + 50;
        applyDisplay();
        saveConfig();
    });
    item("Sleep " + (config.sleepSeconds ? String(config.sleepSeconds) + "s" : String("OFF")), [](int) {
        config.sleepSeconds = config.sleepSeconds >= 120 ? 0 : config.sleepSeconds + 30;
        saveConfig();
    });
    item("Rotate 180: " + toggle(config.rotated), [](int) {
        config.rotated = !config.rotated;
        applyDisplay();
        saveConfig();
    });
    item("Invert: " + toggle(config.invert), [](int) {
        config.invert = !config.invert;
        applyDisplay();
        saveConfig();
    });
    item("Display test", [](int) { testDisplay(); });
}

void buttonSettings() {
    title("Buttons");
    item("Debounce " + String(config.debounce) + "ms", [](int) {
        config.debounce = config.debounce == 50 ? 20 : config.debounce + 10;
        saveConfig();
    });
    item("Hold " + String(config.hold) + "ms", [](int) {
        config.hold = config.hold == 1200 ? 600 : config.hold + 200;
        saveConfig();
    });
    item("Auto repeat " + toggle(config.repeat), [](int) {
        config.repeat = !config.repeat;
        saveConfig();
    });
    item("Repeat " + String(config.repeatMs) + "ms", [](int) {
        config.repeatMs = config.repeatMs == 250 ? 100 : config.repeatMs + 50;
        saveConfig();
    });
    item("Button test", [](int) { testButtons(); });
}

void systemInfo() {
    title("System / v1.0");
    info(ESP.getChipModel());
    info("Cores: " + String(ESP.getChipCores()));
    info("CPU: " + String(ESP.getCpuFreqMHz()) + " MHz");
    info("Flash: " + String(ESP.getFlashChipSize() / 1024) + " KiB");
    info("Heap: " + String(ESP.getFreeHeap() / 1024) + " KiB");
    info("Up " + String(static_cast<uint32_t>(esp_timer_get_time() / 1000000)) + "s");
    info(storageOK ? "NVS OK" : "NVS error");
}

void interfaceSettings() {
    title("Interface");
    info("Serial 115200");
    item("I2C diagnostics", [](int) { diagnoseBus(); });
    item("Debug keys " + toggle(config.debug), [](int) {
        config.debug = !config.debug;
        saveConfig();
    });
}

void storage() {
    int profiles = 0, devices = 0, services = 0;
    for (auto& p : config.profiles) if (p.ssid[0]) ++profiles;
    for (auto& d : config.devices) {
        if (!d.name[0]) continue;
        ++devices;
        for (auto& e : d.endpoints) if (e.port) ++services;
    }
    title("Storage");
    info("Saved WiFi " + String(profiles));
    info("Devices " + String(devices));
    info("Services " + String(services));
    item("Clear history", [](int) {
        confirm("Clear RAM history?", [](int) {
            signalService::clear();
            pingService::clear();
            portService::clear();
            networkService::clear();
        });
    });
    item("Clear WiFi", [](int) {
        confirm("Forget all WiFi?", [](int) { wifiService::forgetAll(); });
    });
    item("Clear devices", [](int) {
        confirm("Delete all devices?", [](int) {
            for (auto& d : config.devices) d = Device{};
            portService::clear();
            saveConfig();
        });
    });
}
}

void settingsPage() {
    using namespace ui;
    title("Settings");
    link("WiFi settings", wifiService::settings);
    link("Display", displaySettings);
    link("Buttons", buttonSettings);
    link("System info", systemInfo);
    link("Interface", interfaceSettings);
    link("Storage", storage);
    item("Restart", [](int) {
        confirm("Restart ESP32?", [](int) { ESP.restart(); });
    });
    item("Factory reset", [](int) {
        confirm("Erase app settings?", [](int) {
            if (resetConfig()) ESP.restart();
            else message("NVS reset failed");
        });
    });
}
