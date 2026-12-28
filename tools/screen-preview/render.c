// Renders every screen state with the real drawing code. Output: one 1360-byte bitmap per
// state (68x160, 1 bit per pixel, MSB first, 1 = dark on the real screen), in the order preview.py expects.
#include <stdio.h>
#include "screens.h"

static lv_color_t buf[SCREEN_W * SCREEN_H];
static FILE *out;

static void save(void) {
    for (int i = 0; i < SCREEN_W * SCREEN_H; i += 8) {
        int byte = 0;
        for (int b = 0; b < 8; b++) {
            byte = byte << 1 | buf[i + b].full; // the panel shows LVGL white as dark
        }
        fputc(byte, out);
    }
}

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) { lv_disp_flush_ready(d); }

int main(int argc, char **argv) {
    static const char *layers[] = {"Base", "Num", "Nav", "Macro"};
    static const int8_t batteries[][2] = {{100, 96}, {62, 48}, {18, 7}, {62, -1}};
    static lv_color_t disp_buf[160 * 10];
    static lv_disp_draw_buf_t db;
    static lv_disp_drv_t drv;

    lv_init();
    lv_disp_draw_buf_init(&db, disp_buf, NULL, 160 * 10);
    lv_disp_drv_init(&drv);
    drv.hor_res = 160;
    drv.ver_res = 68;
    drv.draw_buf = &db;
    drv.flush_cb = flush;
    lv_disp_drv_register(&drv);

    lv_obj_t *canvas = lv_canvas_create(lv_scr_act());
    lv_canvas_set_buffer(canvas, buf, SCREEN_W, SCREEN_H, LV_IMG_CF_TRUE_COLOR);
    out = fopen(argv[1], "wb");

    for (int l = 0; l < 4; l++) {
        for (int s = 0; s < 3; s++) {
            for (int k = 0; k < 3; k++) {
                for (int b = 0; b < 4; b++) {
                    struct left_screen st = {layers[l], s, k, batteries[b][0],
                                             batteries[b][1]};
                    draw_left_screen(canvas, &st);
                    save();
                }
            }
        }
    }
    for (int l = 0; l < 4; l++) {
        draw_right_screen(canvas, l, layers[l], false);
        save();
    }
    draw_right_screen(canvas, -1, "", false);
    save();
    // Home page: dog frames, then its footer for every slot, layer and battery, then the art.
    for (int m = 0; m < DOG_MOODS; m++) {
        for (int f = 0; f < DOG_FRAMES; f++) {
            draw_dog_screen(canvas, m, f, &(struct left_screen){"", 0, 0, 0, 0});
            save();
        }
    }
    for (int s = 0; s < 3; s++) {
        for (int l = 0; l < 4; l++) {
            for (int b = 0; b < 4; b++) {
                struct left_screen st = {layers[l], s, LINK_LINKED, batteries[b][0],
                                         batteries[b][1]};
                draw_dog_screen(canvas, 0, 0, &st);
                save();
            }
        }
    }
    draw_art_screen(canvas);
    save();
    for (int l = 0; l < 4; l++) { // cheat sheet when connected to the PC
        draw_right_screen(canvas, l, layers[l], true);
        save();
    }
    return fclose(out);
}
