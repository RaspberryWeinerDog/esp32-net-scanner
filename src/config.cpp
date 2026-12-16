#include "config.h"

#include <Preferences.h>
#include <lwip/sockets.h>

Config config;
bool storageOK = false;
static Preferences store;
static bool ready = false;
static const char* key = "config1";

bool validHost(const char* ip) {
    in_addr address;
    if (inet_pton(AF_INET, ip, &address) != 1) return false;
    const uint32_t first = ntohl(address.s_addr) >> 24;
    return first > 0 && first != 127 && first < 224;
}

static bool validConfig(const Config& value) {
    if (value.version != 1 || value.preferred < -1 || value.preferred >= profileLimit ||
        !value.historySize || value.historySize > 60 || !value.pingCount ||
        !value.sampleSeconds || !value.pollSeconds || value.hold < 300 ||
        value.repeatMs < 50 || value.tcpTimeout < 100 || value.pingInterval < 100 ||
        value.pingTimeout < 100) return false;

    for (const auto& p : value.profiles) {
        if (p.ssid[32] || p.key[63]) return false;
    }
    for (const auto& d : value.devices) {
        if (d.name[16] || d.ip[15] || (d.name[0] && !validHost(d.ip))) return false;
        for (const auto& e : d.endpoints) {
            if (e.label[16] || (e.label[0] && !e.port)) return false;
        }
    }
    return true;
}

void loadConfig() {
    ready = store.begin("netmenu", false);
    if (!ready) return;
    if (!store.isKey(key)) {
        storageOK = true;
        return;
    }
    Config loaded;
    if (store.getBytesLength(key) == sizeof(loaded) &&
        store.getBytes(key, &loaded, sizeof(loaded)) == sizeof(loaded) &&
        validConfig(loaded)) {
        config = loaded;
        storageOK = true;
    }
}

// One NVS blob keeps the active profile and its contents in sync.
bool saveConfig() {
    storageOK = ready && validConfig(config) &&
                store.putBytes(key, &config, sizeof(config)) == sizeof(config);
    if (!storageOK) Serial.println("NVS write failed. Changes in RAM only.");
    return storageOK;
}

bool resetConfig() {
    if (!ready || !store.clear()) return false;
    config = Config{};
    storageOK = true;
    return true;
}
