#include "radio.h"
#include "history.h"
#include "../menu.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <esp_wifi.h>

namespace networkService {
using namespace ui;
namespace {
QueueHandle_t replies = nullptr;
bool resolving = false;
String answer;
uint32_t lastRefresh;
History strength;
String lastNetwork;
uint32_t lastSample;

void addresses() {
    title("IP / DHCP");
    if (!wifiService::connected()) return info("Offline");
    info("IP " + WiFi.localIP().toString());
    info("GW " + WiFi.gatewayIP().toString());
    info("Mask " + WiFi.subnetMask().toString());
}

void resolve(void*) {
    IPAddress ip;
    uint32_t reply = WiFi.hostByName("example.com", ip) == 1 ? uint32_t(ip) : 0;
    xQueueSend(replies, &reply, 0);
    vTaskDelete(nullptr);
}

void testDNS(int) {
    if (resolving) return;
    if (!replies) replies = xQueueCreate(1, sizeof(uint32_t));
    if (!replies || xTaskCreate(resolve, "dns-check", 4096, nullptr, 1, nullptr) != pdPASS) {
        return message("No memory for DNS");
    }
    resolving = true;
    answer = "Resolving...";
}

void dns() {
    title("DNS / example.com");
    if (!wifiService::connected()) return info("Offline");
    info("DNS1 " + WiFi.dnsIP(0).toString());
    info("DNS2 " + WiFi.dnsIP(1).toString());
    item("Test DNS", testDNS);
    if (answer.length()) info(answer);
}

void interfaceInfo() {
    title("WiFi interface");
    info("Station / 2.4 GHz");
    info(WiFi.macAddress());
    wifi_ap_record_t ap{};
    if (wifiService::connected() && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        info("Channel " + String(ap.primary));
        info(String("AP supports ") + (ap.phy_11n ? "11n" : ap.phy_11g ? "11g" : "11b"));
    }
}

void stats() {
    title("Link statistics");
    info("Online " + String(wifiService::secondsOnline()) + " s");
    info("Drops " + String(wifiService::drops()));
    info("Reconnects " + String(wifiService::reconnects()));
    if (strength.received) {
        info("RSSI " + lastNetwork);
        info("Avg " + String(strength.average()) + " dBm");
        info("Min " + String(strength.minimum) + " dBm");
    }
    item("Reset counters", [](int) { clear(); });
}
}

void clear() {
    wifiService::resetCounts();
    strength = History{};
    answer = "";
}

void tick() {
    if (wifiService::connected() && millis() - lastSample >= 2000) {
        lastSample = millis();
        String ssid = WiFi.SSID();
        if (ssid != lastNetwork) {
            strength = History{};
            lastNetwork = ssid;
            answer = "";
        }
        int rssi = WiFi.RSSI();
        if (rssi < 0 && rssi > -127) strength.add(rssi);
    }
    if (resolving) {
        uint32_t reply;
        if (xQueueReceive(replies, &reply, 0)) {
            resolving = false;
            answer = reply ? IPAddress(reply).toString() : "DNS failed";
            if (showing(dns)) refresh();
        }
    }
    if ((showing(stats) || showing(wifiService::current)) && millis() - lastRefresh >= 2000) {
        lastRefresh = millis();
        refresh();
    }
}

void page() {
    title("Network Info");
    link("Connection", wifiService::current);
    link("IP information", addresses);
    link("DNS information", dns);
    link("WiFi interface", interfaceInfo);
    link("Statistics", stats);
}
}
