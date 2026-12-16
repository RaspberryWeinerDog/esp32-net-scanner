#include "registry.h"
#include "../menu.h"

void mainPage() {
    ui::title("NET SCANNER 1.0");
    ui::link("WiFi Analyzer", wifiService::page);
    ui::link("Signal Monitor", signalService::page);
    ui::link("Channel Analyzer", channelService::page);
    ui::link("Network Info", networkService::page);
    ui::link("Ping Monitor", pingService::page);
    ui::link("Port Monitor", portService::page);
    ui::link("Settings", settingsPage);
}

void tickServices() {
    wifiService::tick();
    signalService::tick();
    networkService::tick();
    pingService::tick();
    portService::tick();
}
