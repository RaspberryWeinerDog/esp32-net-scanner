#pragma once

#include <WiFi.h>
#include "registry.h"

namespace wifiService {
struct AccessPoint {
    String ssid;
    int rssi;
    uint8_t channel;
    wifi_auth_mode_t security;
    uint8_t id[6];
};
struct Channel {
    int count;
    int peak;
    int score;
};
extern Channel channels[14];
extern int total;
using ScanDone = void (*)(bool);
bool scan(ScanDone callback, const uint8_t* watch = nullptr);
int watchedRSSI();
const char* securityName(wifi_auth_mode_t mode);
void current();
}
