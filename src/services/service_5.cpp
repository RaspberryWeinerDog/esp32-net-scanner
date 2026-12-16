#include "registry.h"
#include "history.h"
#include "../config.h"
#include "../menu.h"
#include <WiFi.h>
#include <ping/ping_sock.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <atomic>

namespace pingService {
using namespace ui;
namespace {
History history;
String target;
esp_ping_handle_t session = nullptr;
QueueHandle_t samples = nullptr;
std::atomic<bool> ended{false};
bool stopping = false;
bool cancelled = false;
bool clearWhenDone = false;
bool continuous = false;

// Only the Arduino loop touches the menu and history.
void onReply(esp_ping_handle_t handle, void*) {
    uint32_t elapsed = 0;
    esp_ping_get_profile(handle, ESP_PING_PROF_TIMEGAP, &elapsed, sizeof(elapsed));
    int value = elapsed;
    xQueueSend(samples, &value, portMAX_DELAY);
}

void onTimeout(esp_ping_handle_t, void*) {
    int value = -1;
    xQueueSend(samples, &value, portMAX_DELAY);
}

void onEnd(esp_ping_handle_t, void*) { ended.store(true); }

void stop() {
    if (!session || stopping || ended.load()) return;
    esp_ping_stop(session);
    stopping = cancelled = true;
}

void chartPage() {
    title("RTT / ms");
    if (!history.size) return info("Waiting...");
    int last = history.samples[history.size - 1];
    info(last < 0 ? "Timeout" : String(last) + " ms");
    info("Loss " + String(history.loss()) + "%");
    graph(history.samples, history.size, 0, std::max(history.maximum, 10));
}

void results() {
    title(session ? "Ping / running" : cancelled ? "Ping / stopped" : "Ping / results");
    if (!target.length()) return info("No history");
    item("Graph", [](int) { push(chartPage); });
    info(target);
    info("Sent " + String(history.sent()) + " Lost " + history.lost);
    if (history.sent()) info("Loss " + String(history.loss()) + "%");
    if (history.received) {
        info("Min " + String(history.minimum) + " ms");
        info("Avg " + String(history.average()) + " ms");
        info("Max " + String(history.maximum) + " ms");
    }
    if (session) item("Stop", [](int) { stop(); });
}

void start(const char* ip) {
    if (session) return message("Finishing ping");
    if (!wifiService::connected()) return message("Connect first");
    if (!validHost(ip)) return message("Invalid IPv4");
    if (!samples) samples = xQueueCreate(16, sizeof(int));
    if (!samples) return message("No queue memory");
    esp_ping_config_t options = ESP_PING_DEFAULT_CONFIG();
    if (!ipaddr_aton(ip, &options.target_addr)) return message("Invalid target");
    options.count = continuous ? ESP_PING_COUNT_INFINITE : config.pingCount;
    options.timeout_ms = config.pingTimeout;
    options.interval_ms = config.pingInterval;
    options.data_size = config.pingBytes;
    esp_ping_callbacks_t callbacks{};
    callbacks.on_ping_success = onReply;
    callbacks.on_ping_timeout = onTimeout;
    callbacks.on_ping_end = onEnd;
    ended.store(false);
    if (esp_ping_new_session(&options, &callbacks, &session) != ESP_OK) {
        session = nullptr;
        return message("Ping unavailable");
    }
    if (esp_ping_start(session) != ESP_OK) {
        esp_ping_delete_session(session);
        session = nullptr;
        return message("Ping start failed");
    }
    stopping = cancelled = false;
    history = History{};
    target = ip;
    push(results, stop);
}

void internet() {
    title("Ping Internet");
    item("Cloudflare 1.1.1.1", [](int) { start("1.1.1.1"); });
    item("Google 8.8.8.8", [](int) { start("8.8.8.8"); });
    item("Quad9 9.9.9.9", [](int) { start("9.9.9.9"); });
}

void settings() {
    title("Ping settings");
    item("Count " + String(config.pingCount), [](int) {
        config.pingCount = config.pingCount == 5 ? 10 : config.pingCount == 10 ? 20 : 5;
        saveConfig();
    });
    item("Interval " + String(config.pingInterval) + " ms", [](int) {
        config.pingInterval = config.pingInterval == 2000 ? 500 : 2 * config.pingInterval;
        saveConfig();
    });
    item("Timeout " + String(config.pingTimeout) + " ms", [](int) {
        config.pingTimeout = config.pingTimeout == 3000 ? 750 : 2 * config.pingTimeout;
        saveConfig();
    });
    item("Payload " + String(config.pingBytes) + " B", [](int) {
        config.pingBytes = config.pingBytes == 64 ? 16 : 2 * config.pingBytes;
        saveConfig();
    });
    item("Reset defaults", [](int) {
        config.pingCount = 10;
        config.pingInterval = 1000;
        config.pingTimeout = 1500;
        config.pingBytes = 32;
        saveConfig();
    });
}
}

void clear() {
    clearWhenDone = session != nullptr;
    if (clearWhenDone) return;
    history = History{};
    target = "";
}

void tick() {
    if (!session) return;
    if (!wifiService::connected()) stop();
    bool finished = ended.load();
    int value;
    bool changed = finished;
    while (xQueueReceive(samples, &value, 0)) {
        history.add(value, value < 0);
        changed = true;
    }
    if (finished) {
        esp_ping_delete_session(session);
        session = nullptr;
        if (clearWhenDone) clear();
    }
    if (changed && (showing(results) || showing(chartPage))) refresh();
}

void page() {
    title("Ping Monitor");
    item("Ping gateway", [](int) { start(WiFi.gatewayIP().toString().c_str()); });
    link("Ping Internet", internet);
    item("Custom IPv4", [](int) { prompt("IPv4", Field::IPv4, 15, start); });
    item("Continuous: " + toggle(continuous), [](int) { continuous = !continuous; });
    link("Last results", results);
    link("Ping settings", settings);
}
}
