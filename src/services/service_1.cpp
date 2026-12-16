#include "radio.h"
#include "../config.h"
#include "../menu.h"
#include <algorithm>
#include <esp_wifi.h>
#include <esp_timer.h>

namespace wifiService {
using namespace ui;
Channel channels[14];
int total = 0;
namespace {
constexpr int limit = 28;
AccessPoint networks[limit];
int count = 0;
AccessPoint chosen;
ScanDone pending = nullptr;
uint8_t watchId[6];
bool watchOnly = false;
int watched = 0;
bool chooseForSignal = false;
bool joining = false;
bool online = false;
bool retry = false;
uint32_t started;
uint32_t retrySince;
uint32_t disconnects = 0;
uint32_t returns = 0;
int64_t connectedAt;
int selectedProfile = 0;
Profile active;
int activeSlot = -1;
String result = "Offline";

void list();
void saved();
void details();
void startList(int mode);

void stopConnection() {
    retry = joining = online = false;
    WiFi.disconnect(false, true);
    active = Profile{};
    activeSlot = -1;
    result = "Offline";
}

void startJoin() {
    WiFi.setMinSecurity(active.key[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN);
    WiFi.begin(active.ssid, active.key[0] ? active.key : nullptr);
    joining = true;
    started = millis();
    result = "Connecting...";
    refresh();
}

void saveProfile(int) {
    if (!connected() || !active.ssid[0]) return message("Offline");
    int freeSlot = -1;
    for (int i = 0; i < profileLimit; ++i) {
        if (!strcmp(config.profiles[i].ssid, active.ssid)) {
            freeSlot = i;
            break;
        }
        if (!config.profiles[i].ssid[0] && freeSlot < 0) freeSlot = i;
    }
    if (freeSlot < 0) return message("Forget profile first");
    for (auto& profile : config.profiles) profile.automatic = false;
    active.automatic = true;
    activeSlot = config.preferred = freeSlot;
    config.profiles[freeSlot] = active;
    message(saveConfig() ? "Saved. Auto ON" : "NVS error");
}

void connection() {
    title("WiFi connection");
    info(active.ssid);
    info(status());
    if (connected()) {
        info(WiFi.localIP().toString());
        if (activeSlot < 0) item("Save network", saveProfile);
        else info("Saved");
    }
    if (joining || retry) item("Cancel", [](int) { stopConnection(); back(); });
    else if (!connected()) item("Try again", [](int) { startJoin(); });
}

void connectProfile(const Profile& profile, int slot) {
    if (pending || joining) return message("WiFi busy");
    if (!config.radio) return message("Turn WiFi on");
    stopConnection();
    active = profile;
    activeSlot = slot;
    startJoin();
    push(connection);
}

void password(const char* text) {
    if (chosen.security != WIFI_AUTH_OPEN && strlen(text) < 8) {
        return message("Need 8-63 bytes");
    }
    Profile profile;
    strlcpy(profile.ssid, chosen.ssid.c_str(), sizeof(profile.ssid));
    strlcpy(profile.key, text, sizeof(profile.key));
    connectProfile(profile, -1);
}

void connectChosen(int) {
    if (!chosen.ssid.length()) return message("Hidden SSID");
    switch (chosen.security) {
        case WIFI_AUTH_OPEN:
            confirm("Join open WiFi?", [](int) { password(""); });
            return;
        case WIFI_AUTH_WPA_PSK:
        case WIFI_AUTH_WPA2_PSK:
        case WIFI_AUTH_WPA_WPA2_PSK:
        case WIFI_AUTH_WPA3_PSK:
        case WIFI_AUTH_WPA2_WPA3_PSK:
            prompt("WiFi password", Field::Password, 63, password);
            return;
        default: message("Unsupported auth");
    }
}

void details() {
    title("Network details");
    info(chosen.ssid.length() ? chosen.ssid : "[hidden]");
    info(String(chosen.rssi) + " dBm / CH " + chosen.channel);
    info(String(securityName(chosen.security)) + " 2.4GHz");
    item("Connect", connectChosen);
    item("Monitor signal", [](int) { signalService::monitor(chosen.ssid.c_str(), chosen.id); });
    item("Rescan list", [](int) { back(); back(); startList(0); });
}

void pick(int index) {
    chosen = networks[index];
    if (chooseForSignal) signalService::monitor(chosen.ssid.c_str(), chosen.id);
    else push(details);
}

void list() {
    title("WiFi / " + String(total) + " APs");
    if (!count) info("No APs found");
    for (int i = 0; i < count; ++i) {
        auto& ap = networks[i];
        item(String(ap.rssi) + " " + (ap.ssid.length() ? ap.ssid : "[hidden]"), pick, i);
    }
    if (total > limit) info("Strongest 28 shown");
    item("Scan again", [](int) { back(); startList(chooseForSignal); });
}

void progress() {
    title("WiFi Analyzer");
    info("Scanning 2.4 GHz...");
    info("* Leave");
}

void startList(int mode) {
    if (scan([](bool ok) {
        if (!showing(progress)) return;
        if (ok) replace(list);
        else { back(); message("Scan failed"); }
    })) {
        chooseForSignal = mode;
        push(progress);
    }
}

int automaticSlot() {
    if (config.preferred >= 0 && config.profiles[config.preferred].automatic) return config.preferred;
    return -1;
}

void autoJoin() {
    int index = automaticSlot();
    if (index < 0) return;
    activeSlot = index;
    active = config.profiles[index];
    startJoin();
}

void forget(int i) {
    if (activeSlot == i) stopConnection();
    config.profiles[i] = Profile{};
    if (config.preferred == i) config.preferred = -1;
    back();
    message(saveConfig() ? "Forgot network" : "NVS error");
}

void profilePage() {
    auto& p = config.profiles[selectedProfile];
    title("Saved WiFi");
    info(p.ssid);
    item("Connect", [](int i) { connectProfile(config.profiles[i], i); }, selectedProfile);
    item("Auto: " + toggle(p.automatic), [](int i) {
        auto& savedProfile = config.profiles[i];
        const bool enable = !savedProfile.automatic;
        for (auto& profile : config.profiles) profile.automatic = false;
        savedProfile.automatic = enable;
        config.preferred = enable ? i : -1;
        saveConfig();
    }, selectedProfile);
    item("Forget network", [](int i) { confirm("Forget network?", forget, i); }, selectedProfile);
}

void saved() {
    title("Saved networks");
    bool any = false;
    for (int i = 0; i < profileLimit; ++i) {
        if (!config.profiles[i].ssid[0]) continue;
        any = true;
        item(config.profiles[i].ssid, [](int slot) {
            selectedProfile = slot;
            push(profilePage);
        }, i);
    }
    if (!any) info("Nothing saved");
}

void scanSettings() {
    title("Scan settings");
    item("Hidden: " + toggle(config.hidden), [](int) {
        config.hidden = !config.hidden;
        saveConfig();
    });
    info("Sorted by RSSI");
}

void changeRadio(int) {
    if (pending) return message("Scan in progress");
    if (config.radio) {
        stopConnection();
        WiFi.mode(WIFI_OFF);
        config.radio = false;
    } else {
        config.radio = true;
        begin();
    }
    saveConfig();
}

void recordScan(int found) {
    if (!watchOnly) {
        count = 0;
        total = found;
        for (auto& ch : channels) ch = {0, -127, 0};
    }
    watched = 0;
    for (int i = 0; i < found; ++i) {
        auto* id = WiFi.BSSID(i);
        if (!id) continue;
        int rssi = WiFi.RSSI(i);
        if (watchOnly) {
            if (memcmp(watchId, id, 6) == 0) watched = rssi;
            continue;
        }
        int ch = WiFi.channel(i);
        if (ch < 1 || ch > 13) continue;
        ++channels[ch].count;
        channels[ch].peak = std::max(channels[ch].peak, rssi);
        // Approximate overlap of 20 MHz channels, weighted by signal strength.
        for (int j = 1; j <= 13; ++j) {
            int overlap = std::max(0, 5 - abs(j - ch));
            channels[j].score += overlap * std::max(1, rssi + 100);
        }
        if (count == limit && networks[count - 1].rssi >= rssi) continue;
        int pos = std::min(count, limit - 1);
        while (pos && networks[pos - 1].rssi < rssi) {
            networks[pos] = networks[pos - 1];
            --pos;
        }
        auto& ap = networks[pos];
        ap.ssid = WiFi.SSID(i);
        ap.security = WiFi.encryptionType(i);
        ap.rssi = rssi;
        ap.channel = ch;
        memcpy(ap.id, id, 6);
        if (count < limit) ++count;
    }
}
}

const char* securityName(wifi_auth_mode_t mode) {
    switch (mode) {
        case WIFI_AUTH_OPEN: return "Open";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA";
        case WIFI_AUTH_WPA2_PSK: return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "Enterprise";
        case WIFI_AUTH_WPA3_PSK: return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
        default: return "Other";
    }
}

bool scan(ScanDone callback, const uint8_t* watch) {
    if (!config.radio) { message("Turn WiFi on"); return false; }
    if (pending || joining) { message("WiFi busy"); return false; }
    if (WiFi.scanNetworks(true, config.hidden || watch, false, 220) != WIFI_SCAN_RUNNING) {
        message("Scan start failed");
        return false;
    }
    pending = callback;
    watchOnly = watch != nullptr;
    if (watch) memcpy(watchId, watch, 6);
    return true;
}

bool scanning() { return pending; }
int watchedRSSI() { return watched; }
bool connected() { return config.radio && WiFi.status() == WL_CONNECTED && online; }
unsigned long secondsOnline() { return connected() ? (esp_timer_get_time() - connectedAt) / 1000000 : 0; }
unsigned long drops() { return disconnects; }
unsigned long reconnects() { return returns; }
void resetCounts() { disconnects = returns = 0; }
const char* status() { return config.radio ? result.c_str() : "WiFi off"; }

void begin() {
    WiFi.persistent(false);
    if (!config.radio) return;
    if (!WiFi.mode(WIFI_STA)) {
        result = "Radio error";
        return;
    }
    WiFi.setAutoReconnect(false);
    autoJoin();
}

void tick() {
    if (!config.radio) return;
    if (pending) {
        int found = WiFi.scanComplete();
        if (found != WIFI_SCAN_RUNNING) {
            if (found >= 0) recordScan(found);
            WiFi.scanDelete();
            ScanDone done = pending;
            pending = nullptr;
            done(found >= 0);
        }
    }
    if (WiFi.status() == WL_CONNECTED && active.ssid[0] &&
        (online || WiFi.SSID() == active.ssid)) {
        if (!online) {
            if (retry) ++returns;
            online = true;
            retry = joining = false;
            result = "Connected";
            connectedAt = esp_timer_get_time();
            refresh();
        }
    } else if (online || (joining && millis() - started >= 18000)) {
        if (online) ++disconnects;
        retry = config.reconnect && (online || retry || activeSlot >= 0);
        online = joining = false;
        retrySince = millis();
        WiFi.disconnect();
        result = retry ? "Retry in 20s" : "Link failed";
        refresh();
    }
    if (retry && !joining && !pending && millis() - retrySince >= 20000) startJoin();
}

void current() {
    title("Current network");
    info(status());
    if (!connected()) return;
    info(WiFi.SSID());
    info(String(WiFi.RSSI()) + " dBm / CH " + WiFi.channel());
    info(WiFi.localIP().toString());
    wifi_ap_record_t record{};
    if (esp_wifi_sta_get_ap_info(&record) == ESP_OK) info(securityName(record.authmode));
    if (activeSlot < 0) item("Save network", saveProfile);
}

void forgetAll() {
    stopConnection();
    for (auto& p : config.profiles) p = Profile{};
    config.preferred = -1;
    saveConfig();
}

void selectSignal() { startList(1); }

void settings() {
    title("WiFi settings");
    item("WiFi: " + toggle(config.radio), changeRadio);
    item("Connect", startList);
    item("Disconnect", [](int) { stopConnection(); message("Disconnected"); });
    link("Saved networks", saved);
    item("Reconnect: " + toggle(config.reconnect), [](int) {
        config.reconnect = !config.reconnect;
        if (!config.reconnect && retry) stopConnection();
        saveConfig();
    });
    info(status());
}

void page() {
    title("WiFi Analyzer");
    item("Scan networks", startList);
    link("Saved networks", saved);
    link("Current network", current);
    link("Scan settings", scanSettings);
    link("WiFi settings", settings);
}
}
