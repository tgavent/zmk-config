/*
 * Home page art. Like screens.c, depends only on LVGL so it can be previewed on a PC.
 */

#include <stdio.h>

#include "dog.h"
#include "screens.h"

static lv_color_t *px;

static void dot(int x, int y, bool black) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        px[y * SCREEN_W + x] = black ? lv_color_black() : lv_color_white();
    }
}

static void rect(int x, int y, int w, int h, bool black) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            dot(x + i, y + j, black);
        }
    }
}

static void disc(int cx, int cy, int r, bool black) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r + r / 2) {
                dot(cx + x, cy + y, black);
            }
        }
    }
}

// '#' black, 'o' white, anything else see-through.
static void sprite(int x, int y, int scale, const char *const *rows, int count) {
    for (int r = 0; r < count; r++) {
        for (int c = 0; rows[r][c] != '\0'; c++) {
            if (rows[r][c] == '#' || rows[r][c] == 'o') {
                rect(x + c * scale, y + r * scale, scale, scale, rows[r][c] == '#');
            }
        }
    }
}

static void label(lv_obj_t *canvas, int x, int y, int w, const lv_font_t *font,
                  lv_text_align_t align, const char *str) {
    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.color = lv_color_black();
    dsc.font = font;
    dsc.align = align;
    lv_canvas_draw_text(canvas, x, y, w, &dsc, str);
}

// The nice!view shows LVGL black as light and white as dark (confirmed on the keyboard). The
// Reference page is meant to look that way. The scenes here are drawn as they should appear,
// then flipped with this.
static void invert_rows(int from, int to) {
    for (int i = from * SCREEN_W; i < to * SCREEN_W; i++) {
        px[i].full = !px[i].full;
    }
}

struct point {
    int8_t x;
    int16_t y;
};

// Mountain range through the given ridge points: half-tone slopes, white caps.
static void mountains(const struct point *p, int count, int bottom, int snow) {
    for (int i = 0; i + 1 < count; i++) {
        for (int x = p[i].x; x < p[i + 1].x; x++) {
            int ridge = p[i].y + (p[i + 1].y - p[i].y) * (x - p[i].x) / (p[i + 1].x - p[i].x);
            for (int y = ridge; y < bottom; y++) {
                bool cap = y < snow + (x * 5 % 7) - 3;
                bool shade = p[i + 1].y > p[i].y ? (x + y) % 2 : (x % 2 == 0 && y % 2 == 0);
                dot(x, y, y > ridge && !cap && shade);
            }
        }
    }
}

static void stars(const struct point *p, int count) {
    for (int i = 0; i < count; i++) {
        dot(p[i].x, p[i].y, false);
        if (i % 4 == 0) { // every fourth one twinkles bigger
            dot(p[i].x - 1, p[i].y, false);
            dot(p[i].x + 1, p[i].y, false);
            dot(p[i].x, p[i].y - 1, false);
            dot(p[i].x, p[i].y + 1, false);
        }
    }
}

static void pine(int x, int base, int height) {
    rect(x - 1, base - 3, 2, 3, true);
    for (int i = 0; i < height - 3; i++) {
        int half = 1 + (i % 6) * 2 / 3 + i / 5;
        rect(x - half, base - height + i, half * 2, 1, true);
    }
}

static const struct point left_stars[] = {{8, 9},  {22, 20}, {37, 6},  {30, 33}, {60, 27},
                                          {12, 30}, {47, 38}, {4, 44}, {58, 8},  {44, 20}};
static const struct point left_ridge[] = {{0, 58}, {12, 46}, {22, 56}, {40, 40}, {56, 58}, {68, 50}};

// Small battery with its percentage, 33 px wide.
static void battery(lv_obj_t *canvas, int x, int y, int percent) {
    char value[12] = "--";
    rect(x, y + 3, 11, 8, true);
    rect(x + 1, y + 4, 9, 6, false);
    rect(x + 11, y + 5, 1, 4, true);
    if (percent >= 0) {
        snprintf(value, sizeof(value), "%d", percent);
        rect(x + 2, y + 5, (percent * 7 + 50) / 100, 4, true);
    }
    label(canvas, x + 12, y, 21, &lv_font_montserrat_12, LV_TEXT_ALIGN_RIGHT, value);
}

void draw_dog_screen(lv_obj_t *canvas, int mood, int frame, const struct left_screen *s) {
    static const uint8_t speed[DOG_MOODS] = {0, 0, 4, 8, 12}; // scenery px per frame
    const int ground = 122;

    px = (lv_color_t *)lv_canvas_get_img(canvas)->data;
    rect(0, 0, SCREEN_W, 74, true);
    rect(0, 74, SCREEN_W, SCREEN_H - 74, false);
    stars(left_stars, sizeof(left_stars) / sizeof(left_stars[0]));
    mountains(left_ridge, sizeof(left_ridge) / sizeof(left_ridge[0]), 74, 50);

    // Ground and scenery scroll past; the pattern repeats every 64 px.
    int scroll = frame * speed[mood] % 64;
    rect(0, ground, SCREEN_W, 1, true);
    for (int x = -scroll; x < SCREEN_W; x += 64) {
        rect(x + 6, ground + 3, 7, 1, true);
        rect(x + 27, ground + 5, 4, 1, true);
        rect(x + 44, ground + 3, 9, 1, true);
        dot(x + 34, ground - 1, true);
        dot(x + 35, ground - 2, true);
        dot(x + 37, ground - 2, true);
        dot(x + 38, ground - 1, true);
    }

    int step = frame % 2;
    switch (mood) {
    case DOG_SLEEP: {
        bool in = frame / 4 % 2;
        sprite(10, ground - 2 * DOG_SLEEP_ROWS - (in ? 2 : 0), 2, dog_sleep, DOG_SLEEP_ROWS);
        if (in) { // chest rises
            rect(14, ground - 2, 40, 2, true);
        }
        int z = frame / 4;
        for (int i = 0; i < z; i++) {
            label(canvas, 44 + i * 6, ground - 32 - i * 7, 12, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT, "z");
        }
        break;
    }
    case DOG_SIT:
        sprite(12, ground - 2 * DOG_SIT_ROWS, 2, dog_sit, DOG_SIT_ROWS);
        sprite(4, ground - 10, 2, dog_tail[frame / 2 % 2], 5);
        break;
    case DOG_WALK:
        sprite(7, ground - 2 * (DOG_BODY_ROWS + DOG_LEG_ROWS), 2, dog_body, DOG_BODY_ROWS);
        sprite(7, ground - 2 * DOG_LEG_ROWS, 2, dog_walk[frame % 4], DOG_LEG_ROWS);
        break;
    default: {
        int hop = step ? 0 : 4;
        int y = ground - hop - 2 * (DOG_BODY_ROWS + DOG_LEG_ROWS) + 2;
        sprite(7, y, 2, dog_run_body, DOG_BODY_ROWS);
        sprite(7, y + 2 * DOG_BODY_ROWS, 2, dog_run[step], DOG_LEG_ROWS);
        if (mood == DOG_ZOOM) { // speed lines and kicked-up snow
            rect(0, ground - 46 + step * 3, 14, 1, true);
            rect(2 - step * 2, ground - 39, 9, 1, true);
            rect(42 - step * 8, ground - 44, 16, 1, true);
            dot(2 + step * 2, ground - 4, true);
            dot(5 - step, ground - 7, true);
            dot(1 + step, ground - 9, true);
        }
        break;
    }
    }

    // Flip the scene only: the ground and status area below the dog stay light on black.
    invert_rows(0, ground);

    // Status: device and layer, then the left and right batteries.
    char number[8];
    label(canvas, 1, 129, 66, &lv_font_montserrat_12, LV_TEXT_ALIGN_LEFT,
          slot_name(s->slot, number));
    label(canvas, 1, 129, 66, &lv_font_montserrat_12, LV_TEXT_ALIGN_RIGHT, s->layer);
    battery(canvas, 0, 145, s->battery_left);
    battery(canvas, 35, 145, s->battery_right);
}

static const struct point right_stars[] = {{7, 12}, {20, 5},  {14, 34}, {61, 9},  {26, 47}, {5, 52},
                                           {33, 14}, {62, 48}, {24, 24}, {10, 23}, {38, 52}, {55, 58}};
static const struct point far_ridge[] = {{0, 82}, {14, 62}, {24, 76}, {42, 54}, {58, 78}, {68, 68}};

void draw_art_screen(lv_obj_t *canvas) {
    static const int8_t hill[] = {0, 0, 1, 1, 2, 3, 4, 5, 6, 7, 8, 8, 9, 9, 9, 9, 8};

    px = (lv_color_t *)lv_canvas_get_img(canvas)->data;
    rect(0, 0, SCREEN_W, SCREEN_H, true);
    stars(right_stars, sizeof(right_stars) / sizeof(right_stars[0]));

    disc(46, 30, 13, false); // moon
    disc(41, 26, 2, true);
    disc(50, 34, 3, true);
    disc(49, 22, 1, true);
    disc(41, 36, 1, true);

    mountains(far_ridge, sizeof(far_ridge) / sizeof(far_ridge[0]), 112, 68);

    for (int x = 0; x < SCREEN_W; x++) { // snowy hill
        int top = 104 - hill[x / 4];
        rect(x, top - 1, 1, 1, true);
        rect(x, top, 1, SCREEN_H - top, false);
    }

    pine(6, 116, 26);
    pine(17, 124, 32);
    pine(62, 118, 30);

    sprite(24, 106, 1, cabin, CABIN_ROWS);

    for (int i = 0; i < 9; i++) { // trail to the door
        rect(39 - i * i / 6, 134 + i * 3, 2 + i / 3, 1, true);
    }
    pine(60, 156, 34);
    pine(8, 158, 24);

    invert_rows(0, SCREEN_H);
}
