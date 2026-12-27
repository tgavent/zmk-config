#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

// Portrait drawing area of a nice!view.
#define SCREEN_W 68
#define SCREEN_H 160

enum { LINK_PAIRING, LINK_OFFLINE, LINK_LINKED };

struct left_screen {
    const char *layer;
    const char *slot;      // name of the Bluetooth slot, e.g. "Mac"
    uint8_t link;          // LINK_*
    int8_t battery_left;   // percent, -1 = unknown
    int8_t battery_right;  // percent, -1 = unknown
};

// Both draw upright on a SCREEN_W x SCREEN_H true-color canvas.
void draw_left_screen(lv_obj_t *canvas, const struct left_screen *s);
void draw_right_screen(lv_obj_t *canvas, int layer, const char *name); // layer < 0: no link
