/*
 * Screen designs. Depends only on LVGL, so tools/screen-preview can run it on a PC.
 */

#include <stdio.h>

#include "cheatsheet.h"
#include "screens.h"

static void fill(lv_obj_t *canvas, int x, int y, int w, int h, bool black) {
    lv_color_t *px = (lv_color_t *)lv_canvas_get_img(canvas)->data;
    for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
            if (i >= 0 && i < SCREEN_W && j >= 0 && j < SCREEN_H) {
                px[j * SCREEN_W + i] = black ? lv_color_black() : lv_color_white();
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

static void outline(lv_obj_t *canvas, int x, int y, int w, int h) {
    fill(canvas, x, y, w, h, true);
    fill(canvas, x + 2, y + 2, w - 4, h - 4, false);
}

// Device icons: up to 22 px tall, centered on the screen, top edge at y.
static void draw_pc(lv_obj_t *canvas, int y) { // monitor with a window logo
    outline(canvas, 19, y, 30, 18);
    fill(canvas, 29, y + 4, 10, 10, true);
    fill(canvas, 29, y + 8, 10, 1, false);
    fill(canvas, 34, y + 4, 1, 10, false);
    fill(canvas, 32, y + 18, 4, 2, true);
    fill(canvas, 27, y + 20, 14, 2, true);
}

static void draw_mac(lv_obj_t *canvas, int y) { // laptop
    outline(canvas, 20, y + 2, 28, 17);
    fill(canvas, 15, y + 19, 38, 3, true);
    fill(canvas, 30, y + 19, 8, 1, false);
}

static void draw_ipad(lv_obj_t *canvas, int y) { // upright tablet
    outline(canvas, 26, y, 16, 22);
    fill(canvas, 31, y + 18, 6, 1, true);
}

static const struct {
    const char *name;
    void (*draw_icon)(lv_obj_t *canvas, int y);
} slots[] = {{"PC", draw_pc}, {"Mac", draw_mac}, {"iPad", draw_ipad}};

const char *slot_name(uint8_t slot, char number[8]) {
    if (slot < sizeof(slots) / sizeof(slots[0])) {
        return slots[slot].name;
    }
    snprintf(number, 8, "BT %d", slot + 1);
    return number;
}

void draw_left_screen(lv_obj_t *canvas, const struct left_screen *s) {
    static const char *const link_names[] = {"Pairing", "Offline", "Linked"};

    fill(canvas, 0, 0, SCREEN_W, SCREEN_H, false);

    fill(canvas, 0, 0, SCREEN_W, 36, true);
    text(canvas, 0, 7, SCREEN_W, &lv_font_montserrat_20, LV_TEXT_ALIGN_CENTER, false, s->layer);

    char number[8];
    if (s->slot < sizeof(slots) / sizeof(slots[0])) {
        slots[s->slot].draw_icon(canvas, 42);
    }
    text(canvas, 0, 66, SCREEN_W, &lv_font_montserrat_20, LV_TEXT_ALIGN_CENTER, true,
         slot_name(s->slot, number));
    text(canvas, 0, 90, SCREEN_W, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER, true,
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

void draw_right_screen(lv_obj_t *canvas, int layer, const char *name, bool pc) {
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
                char key = keys[col];
                if (pc && (key == 'm' || key == 'c')) {
                    key = key == 'm' ? 'c' : '\14';
                }
                draw_key(canvas, 1 + col * CELL_W, y, key);
            }
        }
    }
    fill(canvas, 4, 89, SCREEN_W - 8, 1, true);
}
