#include <string.h>

#include "draw.h"

static void draw_line(lv_obj_t *canvas, const char *text, const lv_font_t *font, lv_coord_t y) {
    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.color = lv_color_black();
    dsc.font = font;
    dsc.align = LV_TEXT_ALIGN_CENTER;
    lv_canvas_draw_text(canvas, 0, y, CANVAS_SIZE, &dsc, text);
}

// Same rotation as ZMK's stock nice_view shield.
static void rotate(lv_obj_t *canvas, const lv_color_t *buf) {
    static lv_color_t tmp[CANVAS_SIZE * CANVAS_SIZE];
    memcpy(tmp, buf, sizeof(tmp));

    lv_img_dsc_t img = {0};
    img.data = (const uint8_t *)tmp;
    img.header.cf = LV_IMG_CF_TRUE_COLOR;
    img.header.w = CANVAS_SIZE;
    img.header.h = CANVAS_SIZE;

    lv_canvas_fill_bg(canvas, lv_color_white(), LV_OPA_COVER);
    lv_canvas_transform(canvas, &img, 900, LV_IMG_ZOOM_NONE, -1, 0, CANVAS_SIZE / 2,
                        CANVAS_SIZE / 2, true);
}

void draw_block(lv_obj_t *canvas, lv_color_t *buf, const char *line1, const lv_font_t *font1,
                lv_coord_t y1, const char *line2, const lv_font_t *font2, lv_coord_t y2) {
    lv_canvas_fill_bg(canvas, lv_color_white(), LV_OPA_COVER);
    draw_line(canvas, line1, font1, y1);
    draw_line(canvas, line2, font2, y2);
    rotate(canvas, buf);
}
