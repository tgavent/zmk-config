#pragma once

#include <stdbool.h>
#include <stdint.h>

struct screen_status {
    bool valid; // false until the state is known (right half: until the left half sends it)
    uint8_t layer;
    uint8_t profile;
    bool pc;        // keys go to the PC, not an Apple device
    bool reference; // which page: Reference, or Home
    uint8_t link; // LINK_* in screens.h
    // Percent, 0 = unknown. Only set on the left half.
    uint8_t battery_left;
    uint8_t battery_right;
};

// Safe to call from any thread, and before the display is up.
void screen_status_set(struct screen_status status);

// Left half only: typing speed over the last 5 seconds, and ms since the last key.
int typing_wpm(void);
uint32_t typing_idle_ms(void);

// Left half only: restart the dog after it stopped for sleep or the Reference page.
void screen_wake(void);
