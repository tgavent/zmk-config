#pragma once

#include <stdbool.h>
#include <stdint.h>

enum profile_state {
    PROFILE_PAIRING, // nothing paired on this slot
    PROFILE_OFFLINE, // paired, but that computer isn't connected
    PROFILE_LINKED,  // connected
};

struct screen_status {
    bool valid; // false until the state is known (right half: until the left half sends it)
    uint8_t layer;
    uint8_t profile;
    uint8_t profile_state;
};

// Safe to call from any thread, and before the display is up.
void screen_status_set(struct screen_status status);
