#include "registry.h"

const Service services[] = {
    {"service 1", service_1},
    {"service 2", service_2},
    {"service 3", service_3},
    {"service 4", service_4},
    {"service 5", service_5},
    {"service 6", service_6},
};

const size_t serviceCount = sizeof(services) / sizeof(services[0]);