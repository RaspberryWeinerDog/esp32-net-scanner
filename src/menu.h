#pragma once

#include <Arduino.h>
#include "buttons.h"

namespace ui {
using Page = void (*)();
using Action = void (*)(int);
using Submit = void (*)(const char*);
enum class Field { Text, Password, IPv4, Port };

void beginMenu();
void update();
void refresh();
void home();
void back();
void push(Page page, Page leave = nullptr);
void replace(Page page, Page leave = nullptr);
bool showing(Page page);
void title(const String& name);
void info(const String& text);
void item(const String& label, Action run, int value = 0);
void link(const String& label, Page page);
void graph(const int* values, int count, int low, int high);
void prompt(const char* name, Field kind, size_t limit, Submit submit,
            const char* initial = "");
void confirm(const String& question, Action yes, int value = 0);
void message(const String& text);
String toggle(bool enabled);
void testButtons();
void testDisplay();
void diagnoseBus();
void reinitOLED();
void applyDisplay();
}
