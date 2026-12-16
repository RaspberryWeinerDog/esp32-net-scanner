#pragma once
#include <algorithm>
#include <stdint.h>

// Negative one is a lost ping. RSSI uses only valid samples.
struct History {
    int samples[60] = {};
    int size = 0;
    int minimum = 0;
    int maximum = 0;
    int64_t sum = 0;
    uint32_t received = 0;
    uint32_t lost = 0;

    void add(int sample, bool missing = false, int capacity = 60) {
        if (size >= capacity) {
            std::move(samples + size - capacity + 1, samples + size, samples);
            size = capacity - 1;
        }
        samples[size++] = missing ? -1 : sample;
        if (missing) {
            ++lost;
            return;
        }
        if (!received || sample < minimum) minimum = sample;
        if (!received || sample > maximum) maximum = sample;
        sum += sample;
        ++received;
    }

    int average() const { return received ? sum / received : 0; }
    uint32_t sent() const { return lost + received; }
    unsigned loss() const { return sent() ? uint64_t(lost) * 100 / sent() : 0; }
};
