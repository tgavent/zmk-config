#pragma once

#include <stdbool.h>
#include <stdint.h>

struct screen_status {
    bool valid; // false until the state is known (right half: until the left half sends it)
    uint8_t layer;
    uint8_t profile;
    uint8_t link; // LINK_* in screens.h
    // Percent, 0 = unknown. Only set on the left half.
    uint8_t battery_left;
    uint8_t battery_right;
};

// Safe to call from any thread, and before the display is up.
void screen_status_set(struct screen_status status);
