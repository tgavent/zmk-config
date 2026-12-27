#pragma once

#include <lvgl.h>

// The nice!view is 160x68, mounted in portrait (68 wide, 160 tall). LVGL can't rotate a
// 1-bit display, so each block is drawn upright on a square canvas and then rotated.
#define CANVAS_SIZE 68

// Two centered lines of text on one canvas.
void draw_block(lv_obj_t *canvas, lv_color_t *buf, const char *line1, const lv_font_t *font1,
                lv_coord_t y1, const char *line2, const lv_font_t *font2, lv_coord_t y2);
