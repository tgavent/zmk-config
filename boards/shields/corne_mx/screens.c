/*
 * Screen designs. Depends only on LVGL, so tools/screen-preview can run it on a PC.
 */

#include <stdio.h>

#include "cheatsheet.h"
#include "screens.h"

static void fill(lv_obj_t *canvas, int x, int y, int w, int h, bool black) {
    for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
            if (i >= 0 && i < SCREEN_W && j >= 0 && j < SCREEN_H) {
                lv_canvas_set_px_color(canvas, i, j, black ? lv_color_black() : lv_color_white());
            }
        }
    }
}

static void text(lv_obj_t *canvas, int x, int y, int w, const lv_font_t *font,
                 lv_text_align_t align, bool black, const char *str) {
    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.color = black ? lv_color_black() : lv_color_white();
    dsc.font = font;
    dsc.align = align;
    lv_canvas_draw_text(canvas, x, y, w, &dsc, str);
}

static void battery_row(lv_obj_t *canvas, int y, const char *side, int percent) {
    char value[12] = "--";
    if (percent >= 0) {
        snprintf(value, sizeof(value), "%d", percent);
    }
    text(canvas, 2, y, 12, &lv_font_montserrat_14, LV_TEXT_ALIGN_LEFT, true, side);
    text(canvas, 38, y, 28, &lv_font_montserrat_14, LV_TEXT_ALIGN_RIGHT, true, value);

    fill(canvas, 14, y + 3, 24, 11, true);
    fill(canvas, 15, y + 4, 22, 9, false);
    fill(canvas, 38, y + 6, 2, 5, true);
    if (percent > 0) {
        fill(canvas, 16, y + 5, LV_MAX(1, percent * 20 / 100), 7, true);
    }
}

void draw_left_screen(lv_obj_t *canvas, const struct left_screen *s) {
    static const char *const link_names[] = {"Pairing", "Offline", "Linked"};

    fill(canvas, 0, 0, SCREEN_W, SCREEN_H, false);

    fill(canvas, 0, 0, SCREEN_W, 44, true);
    text(canvas, 0, 11, SCREEN_W, &lv_font_montserrat_20, LV_TEXT_ALIGN_CENTER, false, s->layer);

    text(canvas, 0, 57, SCREEN_W, &lv_font_montserrat_26, LV_TEXT_ALIGN_CENTER, true, s->slot);
    text(canvas, 0, 87, SCREEN_W, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER, true,
         link_names[s->link]);

    fill(canvas, 4, 113, SCREEN_W - 8, 1, true);
    battery_row(canvas, 120, "L", s->battery_left);
    battery_row(canvas, 140, "R", s->battery_right);
}

#define CELL_W 11
#define CELL_H 16

// 8 px wide, double height: narrow enough for 6 keys per row, but still readable.
static void draw_tall_char(lv_obj_t *canvas, int x, int y, char ch) {
    const lv_font_t *font = &lv_font_unscii_8;
    lv_font_glyph_dsc_t g;
    if (!lv_font_get_glyph_dsc(font, &g, ch, 0)) {
        return;
    }
    const uint8_t *bits = lv_font_get_glyph_bitmap(font, ch);
    int top = font->line_height - font->base_line - g.box_h - g.ofs_y;
    for (int i = 0; bits != NULL && i < g.box_w * g.box_h; i++) {
        if (bits[i / 8] >> (7 - i % 8) & 1) {
            fill(canvas, x + g.ofs_x + i % g.box_w, y + 2 * (top + i / g.box_w), 1, 2, true);
        }
    }
}

static void draw_key(lv_obj_t *canvas, int x, int y, char key) {
    if (key == ' ') {
        fill(canvas, x + 5, y + 7, 1, 1, true);
        return;
    }
    if (key == '~') { // the key being held to get this layer
        fill(canvas, x + 1, y + 2, 9, 11, true);
        return;
    }
    for (size_t i = 0; i < sizeof(icons) / sizeof(icons[0]); i++) {
        if (icons[i].key == key) {
            for (int r = 0; r < ICON_SIZE; r++) {
                for (int c = 0; c < ICON_SIZE; c++) {
                    if (icons[i].rows[r][c] == '#') {
                        fill(canvas, x + 1 + c, y + 3 + r, 1, 1, true);
                    }
                }
            }
            return;
        }
    }
    draw_tall_char(canvas, x + 2, y, key);
}

void draw_right_screen(lv_obj_t *canvas, int layer, const char *name) {
    fill(canvas, 0, 0, SCREEN_W, SCREEN_H, false);

    if (layer < 0 || layer >= CHEATSHEET_LAYERS) {
        text(canvas, 0, 71, SCREEN_W, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER, true,
             "No link");
        return;
    }

    fill(canvas, 0, 0, SCREEN_W, 18, true);
    text(canvas, 0, 1, SCREEN_W, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER, false, name);

    for (int row = 0; row < 8; row++) {
        int y = (row < 4 ? 22 : 30) + row * CELL_H;
        const char *keys = cheatsheet[layer][row];
        for (int col = 0; col < 6; col++) {
            bool no_key = (row == 3 && col < 3) || (row == 7 && col > 2);
            if (!no_key) {
                draw_key(canvas, 1 + col * CELL_W, y, keys[col]);
            }
        }
    }
    fill(canvas, 4, 89, SCREEN_W - 8, 1, true);
}
