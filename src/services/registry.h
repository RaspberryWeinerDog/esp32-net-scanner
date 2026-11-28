#pragma once

#include <stddef.h>

struct Service {
    const char* label;
    void (*run)();
};

extern const Service services[];
extern const size_t serviceCount;

void service_1();
void service_2();
void service_3();
void service_4();
void service_5();
void service_6();