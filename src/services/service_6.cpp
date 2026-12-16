#include "registry.h"
#include "../config.h"
#include "../menu.h"
#include <lwip/sockets.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>

namespace portService {
using namespace ui;
namespace {
int deviceIndex;
int endpointIndex;
Device draftDevice;
Endpoint draftEndpoint;
int fd = -1;
uint32_t started;
uint32_t last;
uint32_t failures;
uint32_t checks;
bool live = false;
bool active = false;
String state;
String recent[12];
int recorded = 0;

Device& device() { return config.devices[deviceIndex]; }
Endpoint& endpoint() { return device().endpoints[endpointIndex]; }
void devicePage();
void endpointPage();
void start(int repeat);
void serviceEntry();

void closeConnection() {
    if (fd >= 0) close(fd);
    fd = -1;
}

void stop() {
    active = false;
    closeConnection();
}

void complete(const char* status, bool up) {
    closeConnection();
    ++checks;
    if (!up) ++failures;
    state = status;
    last = millis();
    if (up) state += " " + String(last - started) + "ms";
    for (int i = 11; i > 0; --i) recent[i] = recent[i - 1];
    recent[0] = String(device().name) + "/" + endpoint().label + " " + state;
    if (recorded < 12) ++recorded;
    active = live;
    refresh();
}

// Each check uses only the single endpoint explicitly selected in the UI.
void connectOnce() {
    if (!wifiService::connected()) {
        state = "WiFi offline";
        active = false;
        refresh();
        return;
    }
    started = millis();
    state = "Connecting...";
    sockaddr_in peer{};
    peer.sin_family = AF_INET;
    peer.sin_port = htons(endpoint().port);
    if (!endpoint().port || inet_pton(AF_INET, device().ip, &peer.sin_addr) != 1) {
        return complete("Bad endpoint", false);
    }
    fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd < 0 || fcntl(fd, F_SETFL, O_NONBLOCK) < 0) return complete("Socket error", false);
    int rc = connect(fd, reinterpret_cast<sockaddr*>(&peer), sizeof(peer));
    if (rc == 0) return complete("Connected", true);
    if (errno != EINPROGRESS) return complete("TCP failed", false);
    refresh();
}

void monitor() {
    title(live ? "Live TCP" : "TCP check");
    info(endpoint().label);
    info(String(device().ip) + ":" + endpoint().port);
    info(state);
    info("Checks " + String(checks) + " Fail " + failures);
    if (!active) item("Check again", [](int) { back(); start(0); });
}

void start(int repeat) {
    if (!wifiService::connected()) return message("Connect first");
    live = repeat;
    active = true;
    checks = failures = 0;
    push(monitor, stop);
    connectOnce();
}

void submitPort(const char* text) {
    for (const char* c = text; *c; ++c) {
        if (!isdigit(static_cast<unsigned char>(*c))) return message("Digits only");
    }
    long port = atol(text);
    if (port < 1 || port > 65535) return message("Port 1..65535");
    draftEndpoint.port = port;
    endpoint() = draftEndpoint;
    message(saveConfig() ? "Service saved" : "NVS error");
}

void serviceName(const char* text) {
    if (!*text) return message("Name required");
    strlcpy(draftEndpoint.label, text, sizeof(draftEndpoint.label));
    String previous;
    if (draftEndpoint.port) previous = String(draftEndpoint.port);
    prompt("TCP port", Field::Port, 5, submitPort, previous.c_str());
}

void serviceEntry() {
    draftEndpoint = endpoint();
    prompt("Service name", Field::Text, 16, serviceName, draftEndpoint.label);
}

void addService(int) {
    for (int i = 0; i < serviceLimit; ++i) {
        if (device().endpoints[i].port) continue;
        endpointIndex = i;
        return serviceEntry();
    }
    message("4 services max");
}

void endpointPage() {
    title(endpoint().label);
    info(String(device().ip) + ":" + endpoint().port);
    item("Check TCP", start);
    item("Live monitor", start, 1);
    item("Edit service", [](int) { serviceEntry(); });
    item("Delete service", [](int) {
        confirm("Delete service?", [](int) {
            endpoint() = Endpoint{};
            back();
            saveConfig();
        });
    });
}

void deviceIP(const char* value) {
    if (!validHost(value)) return message("Invalid IPv4");
    strlcpy(draftDevice.ip, value, sizeof(draftDevice.ip));
    device() = draftDevice;
    if (!showing(devicePage)) push(devicePage);
    message(saveConfig() ? "Device saved" : "NVS error");
}

void deviceName(const char* value) {
    if (!value[0]) return message("Name required");
    strlcpy(draftDevice.name, value, sizeof(draftDevice.name));
    prompt("Device IPv4", Field::IPv4, 15, deviceIP, draftDevice.ip);
}

void editDevice(int) {
    draftDevice = device();
    prompt("Device name", Field::Text, 16, deviceName, draftDevice.name);
}

void devicePage() {
    title(device().name);
    info(device().ip);
    for (int i = 0; i < serviceLimit; ++i) {
        const auto& e = device().endpoints[i];
        if (!e.port) continue;
        item(String(e.label) + " " + e.port, [](int slot) {
            endpointIndex = slot;
            push(endpointPage);
        }, i);
    }
    item("Add service", addService);
    item("Edit device", editDevice);
    item("Delete device", [](int) {
        confirm("Delete device?", [](int) {
            device() = Device{};
            back();
            saveConfig();
        });
    });
}

void addDevice(int) {
    for (int i = 0; i < deviceLimit; ++i) {
        if (config.devices[i].name[0]) continue;
        deviceIndex = i;
        return editDevice(0);
    }
    message("4 devices max");
}

void devices() {
    title("My devices");
    for (int i = 0; i < deviceLimit; ++i) {
        if (!config.devices[i].name[0]) continue;
        item(config.devices[i].name, [](int slot) {
            deviceIndex = slot;
            push(devicePage);
        }, i);
    }
    item("Add device", addDevice);
}

void history() {
    title("Recent TCP checks");
    if (!recorded) info("No history");
    for (int i = 0; i < recorded; ++i) info(recent[i]);
}

void settings() {
    title("TCP settings");
    item("Repeat " + String(config.pollSeconds) + " s", [](int) {
        config.pollSeconds = config.pollSeconds == 15 ? 30 : config.pollSeconds == 30 ? 60 : 15;
        saveConfig();
    });
    item("Timeout " + String(config.tcpTimeout) + " ms", [](int) {
        config.tcpTimeout = config.tcpTimeout == 3000 ? 750 : 2 * config.tcpTimeout;
        saveConfig();
    });
}
}

void clear() {
    recorded = 0;
    for (auto& line : recent) line = "";
}

void tick() {
    if (!active) return;
    if (!wifiService::connected()) {
        stop();
        state = "WiFi offline";
        return refresh();
    }
    if (fd < 0) {
        if (millis() - last >= config.pollSeconds * 1000UL) connectOnce();
        return;
    }
    if (millis() - started >= config.tcpTimeout) return complete("Timeout", false);
    fd_set writable;
    FD_ZERO(&writable);
    FD_SET(fd, &writable);
    fd_set failed = writable;
    timeval wait{};
    int ready = select(fd + 1, nullptr, &writable, &failed, &wait);
    if (ready == 0) return;
    int error = 0;
    socklen_t len = sizeof(error);
    if (ready < 0 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &len) != 0) {
        return complete("Socket error", false);
    }
    complete(error ? "TCP failed" : "Connected", !error);
}

void page() {
    title("Port Monitor");
    link("My devices", devices);
    item("Add device", addDevice);
    link("History", history);
    link("Settings", settings);
}
}
