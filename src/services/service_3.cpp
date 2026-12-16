#include "radio.h"
#include "../menu.h"
#include <esp_wifi.h>
#include <algorithm>

namespace channelService {
using namespace ui;
using wifiService::channels;
namespace {
int selected = 1;
int first = 1;
int last = 11;
Page afterScan;
bool available = false;

void details() {
    title("Channel " + String(selected));
    const auto& channel = channels[selected];
    info("APs: " + String(channel.count));
    if (channel.count) info("Peak: " + String(channel.peak) + " dBm");
    info("Overlap score " + String(channel.score));
    info("Lower is better");
}

void channelList() {
    title("CH / APs / peak dBm");
    for (int i = first; i <= last; ++i) {
        auto& ch = channels[i];
        String line = String(i) + "    " + ch.count + "    ";
        line += ch.count ? String(ch.peak) : "--";
        item(line, [](int index) { selected = index; push(details); }, i);
    }
}

void chartPage() {
    title("APs per channel");
    int counts[13] = {};
    int peak = 1;
    for (int i = first; i <= last; ++i) {
        counts[i - first] = channels[i].count;
        peak = std::max(peak, channels[i].count);
    }
    info("CH " + String(first) + " to " + last);
    info("Scale 0.." + String(peak) + " APs");
    graph(counts, last - first + 1, 0, peak);
}

void advisor() {
    title("Channel advisor");
    if (!wifiService::total) return info("No APs observed");
    int best = 0;
    for (int i : {1, 6, 11}) {
        if (i < first || i > last) continue;
        if (!best || channels[i].score < channels[best].score) best = i;
    }
    if (!best) return info("No candidates");
    info("Estimate: CH " + String(best));
    for (int i : {1, 6, 11}) {
        if (i >= first && i <= last) info("CH " + String(i) + " score " + channels[i].score);
    }
    info("20 MHz estimate");
}

void progress() {
    title("Channel Analyzer");
    info("Scanning...");
}

void analyze(int option) {
    Page views[] = {channelList, chartPage, advisor};
    afterScan = views[option];
    if (wifiService::scan([](bool ok) {
        if (!showing(progress)) return;
        if (!ok) { back(); return message("Scan failed"); }
        wifi_country_t country{};
        if (esp_wifi_get_country(&country) == ESP_OK && country.nchan && country.schan >= 1) {
            first = country.schan;
            last = std::min(13, first + country.nchan - 1);
        }
        available = true;
        replace(afterScan);
    })) push(progress);
}
}

void page() {
    title("Channel Analyzer");
    item("Analyze channels", analyze, 0);
    item("Channel graph", analyze, 1);
    item("Best channel", analyze, 2);
    if (available) link("Last channel list", channelList);
}
}
