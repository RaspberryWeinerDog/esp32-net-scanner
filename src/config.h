#pragma once

#include <stdint.h>
#include "board_config.h"

constexpr int profileLimit = 4;
constexpr int deviceLimit = 4;
constexpr int serviceLimit = 4;

struct Profile {
    char ssid[33] = {};
    char key[64] = {};
    bool automatic = false;
};

struct Endpoint {
    char label[17] = {};
    uint16_t port = 0;
};

struct Device {
    char name[17] = {};
    char ip[16] = {};
    Endpoint endpoints[serviceLimit];
};

struct Config {
    uint32_t version = 1;
    Profile profiles[profileLimit];
    Device devices[deviceLimit];
    int8_t preferred = -1;
    bool radio = true;
    bool reconnect = true;
    bool invert = false;
    bool rotated = false;
    bool repeat = true;
    bool debug = false;
    bool hidden = false;
    uint8_t contrast = 150;
    uint8_t sleepSeconds = 60;
    uint8_t debounce = board::debounceMs;
    uint16_t hold = 800;
    uint16_t repeatMs = 150;
    uint8_t sampleSeconds = 1;
    uint8_t historySize = 60;
    uint8_t pingCount = 10;
    uint16_t pingInterval = 1000;
    uint16_t pingTimeout = 1500;
    uint8_t pingBytes = 32;
    uint8_t pollSeconds = 15;
    uint16_t tcpTimeout = 1500;
};

extern Config config;
extern bool storageOK;
void loadConfig();
bool saveConfig();
bool resetConfig();
bool validHost(const char* ip);
