#include "radio.h"
#include "history.h"
#include "../menu.h"
#include "../config.h"

namespace signalService {
using namespace ui;
namespace {
History history;
String name;
bool running = false;
bool selected = false;
bool waiting = false;
bool missing = false;
uint8_t id[6];
uint32_t last;

const char* quality(int dbm) {
    if (dbm >= -50) return "Excellent";
    if (dbm >= -60) return "Good";
    if (dbm >= -70) return "Normal";
    if (dbm >= -80) return "Weak";
    return "Very weak";
}

void stats() {
    title("Signal history");
    if (!history.size) return info("No samples");
    info(name);
    info("Min " + String(history.minimum) + " Max " + history.maximum);
    info("Avg " + String(history.average()) + " dBm");
    info("Samples " + String(history.received));
    item("Reset statistics", [](int) { clear(); });
}

void graphPage() {
    title("RSSI / -100..-25");
    if (!history.size) return info("No samples");
    info(name);
    info(missing ? "No signal" : String(history.samples[history.size - 1]) + " dBm");
    graph(history.samples, history.size, -100, -25);
}

void live() {
    title("Signal Monitor");
    item("Graph", [](int) { push(graphPage); });
    info(name);
    if (missing) info("No signal");
    else if (!history.size) info("Measuring...");
    else {
        const int value = history.samples[history.size - 1];
        info(String(value) + " dBm / " + quality(value));
        info("Avg " + String(history.average()) + " dBm");
        info("Min " + String(history.minimum) + " Max " + history.maximum);
    }
    link("Statistics", stats);
}

void monitorSettings() {
    title("Signal settings");
    item("Sample: " + String(config.sampleSeconds) + "s", [](int) {
        config.sampleSeconds = config.sampleSeconds == 1 ? 2 : config.sampleSeconds == 2 ? 5 : 1;
        saveConfig();
    });
    item("History: " + String(config.historySize), [](int) {
        config.historySize = config.historySize == 60 ? 20 : config.historySize + 20;
        saveConfig();
        clear();
    });
    info("Other APs: >=5s");
    item("Reset statistics", [](int) { clear(); });
}

void record(int value) {
    missing = value >= 0 || value < -126;
    if (!missing) history.add(value, false, config.historySize);
    if (showing(live) || showing(graphPage) || showing(stats)) refresh();
}

void stop() {
    running = false;
    waiting = false;
}
}

void clear() { history = History{}; }

void monitor(const char* ssid, const uint8_t* bssid) {
    if (wifiService::scanning()) return message("Scan in progress");
    clear();
    name = *ssid ? ssid : "[hidden]";
    selected = bssid != nullptr;
    if (selected) memcpy(id, bssid, 6);
    running = true;
    missing = false;
    last = millis() - 6000;
    push(live, stop);
}

void tick() {
    if (!running || waiting) return;
    uint32_t interval = selected ? 5000 : config.sampleSeconds * 1000UL;
    if (millis() - last < interval) return;
    last = millis();
    if (!selected) {
        record(wifiService::connected() ? WiFi.RSSI() : 0);
        return;
    }
    waiting = wifiService::scan([](bool ok) {
        if (!waiting) return;
        waiting = false;
        record(ok ? wifiService::watchedRSSI() : 0);
    }, id);
    if (!waiting) record(0);
}

void page() {
    title("Signal Monitor");
    item("Current network", [](int) {
        if (!wifiService::connected()) return message("Connect first");
        monitor(WiFi.SSID().c_str(), nullptr);
    });
    item("Select network", [](int) { wifiService::selectSignal(); });
    link("Signal history", stats);
    link("History graph", graphPage);
    link("Monitor settings", monitorSettings);
}
}
