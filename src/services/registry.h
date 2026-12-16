#pragma once
#include <stdint.h>

namespace wifiService {
void page();
void settings();
void selectSignal();
void begin();
void tick();
void forgetAll();
bool scanning();
bool connected();
unsigned long secondsOnline();
unsigned long drops();
unsigned long reconnects();
void resetCounts();
const char* status();
}

namespace signalService {
void page();
void tick();
void monitor(const char* ssid, const uint8_t* bssid);
void clear();
}

namespace channelService { void page(); }
namespace networkService {
void page();
void tick();
void clear();
}
namespace pingService {
void page();
void tick();
void clear();
}
namespace portService {
void page();
void tick();
void clear();
}

void settingsPage();
void mainPage();
void tickServices();
