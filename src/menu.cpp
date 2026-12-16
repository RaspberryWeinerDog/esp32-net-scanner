#include "menu.h"
#include "config.h"
#include "services/registry.h"
#include <WiFi.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <algorithm>
#include <ctype.h>
#include <memory>

namespace ui {
namespace {
constexpr int rowLimit = 40;
constexpr int depthLimit = 12;
struct Level {
    Page page;
    Page leave;
    int cursor;
};
struct Row {
    String label;
    Page page;
    Action action;
    int value;
    int number;
};
Level stack[depthLimit] = {{mainPage, nullptr, 0}};
int depth = 0;
Row rows[rowLimit];
int rowCount = 0;
int choices = 0;
String heading;
String notice;
bool dirty = true;
uint32_t lastInput;
bool sleeping = false;
bool busReady = false;
uint8_t address = 0;
using Panel = U8G2_SSD1306_128X64_NONAME_F_HW_I2C;
std::unique_ptr<Panel> panel;
int chart[60];
int points = 0;
int lower, upper;
String question;
Action confirmed;
int confirmedValue;
String detail;
bool inTest = false;
uint32_t lastStatus = 0;
const char* symbols = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
struct Editor {
    const char* name;
    Field kind;
    size_t limit;
    Submit done;
    String buffer;
    int position;
};
Editor editor{};
char serialLine[96] = {};
size_t used = 0;
bool overflow = false;
bool afterCR = false;
bool rejectLine = false;

void clearLine() {
    memset(serialLine, 0, sizeof(serialLine));
    used = 0;
    overflow = false;
}

void clearEditor() {
    for (size_t i = 0; i < editor.buffer.length(); ++i) editor.buffer.setCharAt(i, ' ');
    editor = Editor{};
    if (used || overflow) rejectLine = true;
    clearLine();
}

String safe(String text) {
    for (size_t i = 0; i < text.length(); ++i) {
        const uint8_t c = text[i];
        if (c < 32 || c == 127) text.setCharAt(i, '?');
    }
    return text;
}

void addRow(const String& label, Page page, Action action, int value) {
    if (rowCount == rowLimit) return;
    const int number = page || action ? ++choices : 0;
    rows[rowCount++] = {safe(label), page, action, value, number};
}

void confirmPage() {
    title("Confirm");
    info(question);
    item("No", [](int) { back(); });
    item("Yes", [](int) {
        back();
        confirmed(confirmedValue);
    });
}

void detailPage() {
    title("Details");
    size_t start = 0;
    while (start < detail.length()) {
        size_t end = std::min(start + 19, size_t(detail.length()));
        while (end > start && end < detail.length() && (detail[end] & 0xC0) == 0x80) --end;
        if (end == start) ++end;
        info(detail.substring(start, end));
        start = end;
    }
}

const char* alphabet() {
    if (editor.kind == Field::IPv4) return "0123456789.";
    if (editor.kind == Field::Port) return "0123456789";
    return symbols;
}

void showEditor() {
    title(editor.name);
    String content;
    if (editor.kind == Field::Password) {
        for (size_t i = 0; i < editor.buffer.length(); ++i) content += '*';
    } else {
        content = editor.buffer;
    }
    if (content.length() > 17) content = content.substring(content.length() - 17);
    info(content + "_");
    const char* set = alphabet();
    int count = strlen(set);
    String token = editor.position == count ? "OK" : editor.position == count + 1 ? "Cancel" :
                   set[editor.position] == ' ' ? "SPACE" : String(set[editor.position]);
    String strip;
    for (int i = -8; i <= 8; ++i) {
        const int offset = (editor.position + i + count + 2) % (count + 2);
        if (!i) strip += '[';
        strip += offset == count ? '+' : offset == count + 1 ? '~' : set[offset];
        if (!i) strip += ']';
    }
    info(strip);
    info("Key " + token + "   " + editor.buffer.length() + "/" + editor.limit);
    info("# add   * delete");
}

void submitText(const char* value) {
    if (strlen(value) > editor.limit) {
        message("Too long");
        return;
    }
    auto done = editor.done;
    char copy[65] = {};
    strlcpy(copy, value, sizeof(copy));
    clearEditor();
    dirty = true;
    done(copy);
    memset(copy, 0, sizeof(copy));
}

void editKey(Key key) {
    const char* set = alphabet();
    int count = strlen(set);
    if (key == Key::Up || key == Key::Down) {
        int step = key == Key::Down ? 1 : -1;
        editor.position = (editor.position + step + count + 2) % (count + 2);
    } else if (key == Key::More || (key == Key::Open && editor.position == count)) {
        submitText(editor.buffer.c_str());
    } else if (key == Key::Back) {
        if (editor.buffer.length()) editor.buffer.remove(editor.buffer.length() - 1);
        else clearEditor();
    } else if (key == Key::Open) {
        if (editor.position == count + 1) clearEditor();
        else if (editor.buffer.length() < editor.limit) editor.buffer += set[editor.position];
        else message("Too long");
    }
    dirty = true;
}

void selectRow(int index) {
    if (index < 0 || index >= rowCount) return;
    stack[depth].cursor = index;
    const auto& row = rows[index];
    if (row.page) push(row.page);
    else if (row.action) row.action(row.value);
    else if (!showing(detailPage) && row.label.length() > 19) {
        detail = row.label;
        push(detailPage);
    }
    dirty = true;
}

bool wake() {
    lastInput = millis();
    if (!sleeping) return false;
    sleeping = false;
    if (panel) panel->setPowerSave(0);
    dirty = true;
    return true;
}

void handle(Key key) {
    if (wake()) return;
    notice = "";
    dirty = true;
    if (key == Key::Home) return home();
    if (inTest) return;
    if (editor.done) return editKey(key);
    if (key == Key::Back) return back();
    if (key == Key::More) {
        if (rowCount) {
            detail = rows[stack[depth].cursor].label;
            if (!showing(detailPage)) push(detailPage);
        }
        return;
    }
    if (!rowCount) return;
    int& index = stack[depth].cursor;
    if (key == Key::Open) return selectRow(index);
    index = (index + (key == Key::Up ? rowCount - 1 : 1)) % rowCount;
}

void command(char* text) {
    wake();
    dirty = true;
    notice = "";
    if (editor.done) {
        if (strcmp(text, "/cancel") == 0) clearEditor();
        else if (strncmp(text, "//", 2) == 0) submitText(text + 1);
        else submitText(text);
        return;
    }
    if (!text[0]) return;
    if (!text[1]) {
        switch (toupper(static_cast<unsigned char>(text[0]))) {
            case 'H': return home();
            case 'R': return refresh();
            case '0':
            case '*': return back();
            case 'U': return handle(Key::Up);
            case 'D': return handle(Key::Down);
            case '#': return handle(Key::Open);
        }
    }
    char* end;
    long number = strtol(text, &end, 10);
    if (*end == 0 && number > 0) {
        for (int i = 0; i < rowCount; ++i) {
            if (rows[i].number == number) return selectRow(i);
        }
    }
    message("Invalid option");
}

// Process at most one complete command per frame, even when pasting several lines.
void readSerial() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' && afterCR) {
            afterCR = false;
            continue;
        }
        afterCR = c == '\r';
        if (c == '\r' || c == '\n') {
            if (rejectLine) rejectLine = false;
            else if (overflow) message("Line too long");
            else {
                serialLine[used] = 0;
                used = 0;
                command(serialLine);
            }
            clearLine();
            break;
        }
        if (c == 8 || c == 127) {
            if (used) --used;
        } else if (static_cast<uint8_t>(c) >= 32) {
            if (used < sizeof(serialLine) - 1) serialLine[used++] = c;
            else overflow = true;
        }
    }
}

void printScreen() {
    Serial.printf("\r\n-- %s --\r\n", heading.c_str());
    if (!depth && !editor.done) {
        Serial.printf("WiFi: %s | OLED: %s | NVS: %s\r\n", wifiService::status(),
                      panel ? "ACK" : "no ACK", storageOK ? "OK" : "error");
    }
    if (editor.done) {
        Serial.printf("Enter a line (max %u bytes), /cancel to go back. Echo off.\r\n",
                      static_cast<unsigned>(editor.limit));
    } else {
        for (int i = 0; i < rowCount; ++i) {
            const auto& row = rows[i];
            if (row.number) Serial.printf("%c [%d] ", i == stack[depth].cursor ? '>' : ' ', row.number);
            else Serial.print("  ");
            Serial.println(row.label);
        }
        if (points) {
            Serial.print("  |");
            for (int i = 0; i < points; ++i) {
                int level = (chart[i] - lower) * 8 / (upper - lower);
                Serial.write(chart[i] < lower ? 'x' : ".:-=+*#%@"[constrain(level, 0, 8)]);
            }
            Serial.println("|");
        }
        Serial.println("  0 Back   H Home   R Redraw   U/D Move   # OK");
    }
    if (notice.length()) Serial.println("! " + notice);
}

void writeOLED(int x, int y, const String& line, int limit) {
    int printed = 0;
    for (size_t i = 0; i < line.length() && printed < limit; ++i) {
        uint8_t c = line[i];
        if ((c & 0xC0) == 0x80) continue;
        if ((c == 0xD0 || c == 0xD1) && i + 1 < line.length() && (line[i+1] & 0xC0) == 0x80) {
            uint16_t code = ((c & 31) << 6) | (line[++i] & 63);
            panel->setFont(u8g2_font_5x8_t_cyrillic);
            panel->drawGlyph(x + printed * 6, y, code);
            panel->setFont(u8g2_font_6x10_tf);
        } else {
            panel->drawGlyph(x + printed * 6, y, c < 127 ? c : '?');
        }
        ++printed;
    }
}

void drawOLED() {
    if (!panel || sleeping) return;
    auto& p = *panel;
    p.clearBuffer();
    p.setDrawColor(1);
    p.setFont(u8g2_font_6x10_tf);
    writeOLED(0, 8, heading, 19);
    if (wifiService::connected()) {
        const int strength = constrain((WiFi.RSSI() + 100) / 12, 1, 4);
        for (int i = 0; i < strength; ++i) p.drawBox(116 + 3*i, 7 - i*2, 2, 2 + i*2);
    }
    p.drawHLine(0, 10, 128);
    int index = stack[depth].cursor;
    const int visible = points ? 2 : 4;
    int first = std::max(0, std::min(index - 1, rowCount - visible));
    for (int i = first; i < rowCount && i < first + visible; ++i) {
        const int y = 12 + (i - first) * 10;
        if (i == index && !editor.done && !inTest) {
            p.drawBox(0, y, rowCount > visible ? 123 : 128, 10);
            p.setDrawColor(0);
        }
        writeOLED(2, y + 8, rows[i].label, 20);
        p.setDrawColor(1);
    }
    if (rowCount > visible) {
        const int track = visible * 10;
        const int thumb = track * visible / rowCount;
        const int offset = (track - thumb) * first / (rowCount - visible);
        p.drawBox(125, 12 + offset, 3, thumb);
    }
    if (points) {
        for (int i = 0; i < points; ++i) {
            const int height = 1 + (chart[i] - lower) * 18 / (upper - lower);
            const int x = i * 126 / points;
            if (chart[i] < lower) p.drawPixel(x, 52);
            else if (chart[i] != 0 || lower < 0) {
                p.drawBox(x, 52 - constrain(height, 1, 19), std::max(1, 126 / points - 1),
                          constrain(height, 1, 19));
            }
        }
    }
    p.drawHLine(0, 53, 128);
    String footer = "# OK  * Back";
    if (inTest) footer = "Hold * Home";
    else if (editor.done) footer = "Hold # OK   * Home";
    else if (!depth) footer = wifiService::connected() ? String(WiFi.RSSI()) + "dBm" : wifiService::status();
    if (!editor.done && !inTest && rowCount) footer += " " + String(index + 1) + "/" + String(rowCount);
    if (!storageOK && !editor.done && !notice.length()) footer = "NVS error / RAM only";
    writeOLED(1, 62, notice.length() ? notice : footer, 21);
    p.sendBuffer();
}

void rebuild() {
    rowCount = choices = points = 0;
    if (editor.done) showEditor();
    else stack[depth].page();
    stack[depth].cursor = std::max(0, std::min(stack[depth].cursor, rowCount - 1));
    printScreen();
    drawOLED();
    dirty = false;
}

void buttonsPage() {
    title("Button test");
    const char* labels[] = {"Up", "Down", "#", "*"};
    for (int i = 0; i < 4; ++i) info(String(labels[i]) + (keyDown(i) ? " DOWN" : " free"));
}

void displayPage() {
    title("Display test");
    info(panel ? "OLED ACK" : "No OLED ACK");
    info("0123456789 ABCDEFG");
    info("####################");
    info("....................");
}

String diagnostics;
void busPage() {
    title("I2C diagnostics");
    info("SDA " + String(board::sda) + " / SCL " + board::scl);
    info(diagnostics);
    item("Probe again", [](int) { reinitOLED(); });
}
}

void title(const String& name) { heading = safe(name); }
void info(const String& text) { addRow(text, nullptr, nullptr, 0); }
void item(const String& text, Action run, int value) { addRow(text, nullptr, run, value); }
void link(const String& text, Page page) { addRow(text, page, nullptr, 0); }
void refresh() { dirty = true; }
bool showing(Page page) { return stack[depth].page == page; }
String toggle(bool enabled) { return enabled ? "ON" : "OFF"; }
void message(const String& text) {
    notice = safe(text);
    refresh();
}
void graph(const int* values, int count, int low, int high) {
    if (high <= low) return;
    points = constrain(count, 0, 60);
    lower = low;
    upper = high;
    std::copy_n(values, points, chart);
}

void push(Page page, Page leave) {
    if (depth + 1 == depthLimit) return message("Menu depth limit");
    stack[++depth] = {page, leave, 0};
    dirty = true;
}
void back() {
    if (editor.done) clearEditor();
    else if (depth) {
        auto leave = stack[depth--].leave;
        if (leave) leave();
    }
    dirty = true;
}
void replace(Page page, Page leave) {
    back();
    push(page, leave);
}
void home() {
    clearEditor();
    while (depth) back();
    stack[0].cursor = 0;
    dirty = true;
}

void prompt(const char* name, Field kind, size_t limit, Submit submit, const char* initial) {
    editor = {name, kind, std::min(limit, size_t(63)), submit, String(initial), 0};
    dirty = true;
}
void confirm(const String& text, Action yes, int value) {
    question = text;
    confirmed = yes;
    confirmedValue = value;
    push(confirmPage);
    stack[depth].cursor = 1;
}
void testButtons() {
    inTest = true;
    push(buttonsPage, [] { inTest = false; });
}
void testDisplay() { push(displayPage); }
void diagnoseBus() {
    reinitOLED();
    push(busPage);
}

void applyDisplay() {
    if (!panel) return;
    panel->setFlipMode(config.rotated);
    panel->setContrast(config.contrast);
    panel->sendF("c", config.invert ? 0xA7 : 0xA6);
}

void reinitOLED() {
    panel.reset();
    address = 0;
    sleeping = false;
    if (busReady) Wire.end();
    constexpr uint8_t sda = board::sda;
    constexpr uint8_t scl = board::scl;
    busReady = Wire.begin(sda, scl, board::i2cHz);
    diagnostics = "I2C init failed";
    if (!busReady) return;
    Wire.setTimeOut(25);
    diagnostics = "No ACK 0x3C/0x3D";
    for (uint8_t candidate : {0x3C, 0x3D}) {
        Wire.beginTransmission(candidate);
        if (Wire.endTransmission() != 0) continue;
        address = candidate;
        diagnostics = address == 0x3C ? "ACK 0x3C" : "ACK 0x3D";
        panel.reset(new Panel(U8G2_R0, U8X8_PIN_NONE, scl, sda));
        panel->setBusClock(board::i2cHz);
        panel->setI2CAddress(address << 1);
        panel->begin();
        panel->setFontMode(1);
        applyDisplay();
        break;
    }
    Serial.printf("I2C SDA=%u SCL=%u: %s\r\n", sda, scl, diagnostics.c_str());
}

void beginMenu() {
    reinitOLED();
    if (panel) {
        panel->clearBuffer();
        panel->setFont(u8g2_font_6x10_tf);
        writeOLED(10, 12, "ESP32 NET SCANNER", 18);
        panel->drawHLine(8, 17, 112);
        writeOLED(10, 30, diagnostics, 18);
        writeOLED(10, 42, storageOK ? "Settings: ready" : "Settings: error", 18);
        writeOLED(10, 54, wifiService::status(), 18);
        panel->sendBuffer();
        delay(650);
    }
    lastInput = millis();
    rebuild();
}

void update() {
    static uint8_t previous = 0;
    if (dirty) rebuild();
    if (millis() - lastStatus >= 2000) {
        lastStatus = millis();
        if (!depth && !editor.done && wifiService::connected()) drawOLED();
    }
    readSerial();
    Key key;
    if (readPress(key)) {
        if (config.debug && !editor.done) Serial.printf("Button event %d\n", int(key));
        handle(key);
    }
    if (inTest) {
        uint8_t mask = 0;
        for (int i = 0; i < 4; ++i) if (keyDown(i)) mask |= 1 << i;
        if (mask != previous) refresh();
        previous = mask;
    }
    if (panel && !sleeping && config.sleepSeconds &&
        millis() - lastInput >= config.sleepSeconds * 1000UL) {
        sleeping = true;
        panel->setPowerSave(1);
    }
    if (dirty) rebuild();
}
}
