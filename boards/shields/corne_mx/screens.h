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
    uint8_t slot;          // Bluetooth slot, from 0
    uint8_t link;          // LINK_*
    int8_t battery_left;   // percent, -1 = unknown
    int8_t battery_right;  // percent, -1 = unknown
};

// The dog's mood, from typing speed.
enum { DOG_SLEEP, DOG_SIT, DOG_WALK, DOG_RUN, DOG_ZOOM, DOG_MOODS };
#define DOG_FRAMES 16 // every animation loops after this many frames

const char *slot_name(uint8_t slot, char number[8]);

// Home page: the dog on the left half, a night landscape on the right half.
void draw_dog_screen(lv_obj_t *canvas, int mood, int frame, const struct left_screen *s);
void draw_art_screen(lv_obj_t *canvas);

// Reference page. Both draw upright on a SCREEN_W x SCREEN_H true-color canvas.
void draw_left_screen(lv_obj_t *canvas, const struct left_screen *s);
// layer < 0: no link. pc: show Ctrl and Win where Apple devices get Cmd and Ctrl.
void draw_right_screen(lv_obj_t *canvas, int layer, const char *name, bool pc);
