/*
 * Shows the designs in screens.c on the nice!view: status on the left half, layer cheat
 * sheet on the right half.
 */

#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>

#include <zmk/display.h>
#include <zmk/display/status_screen.h>

#include "screens.h"
#include "status_screen.h"

// Layer names come from `display-name` in the keymap file, which both halves are built with.
#define LAYER_NAME(node) DT_PROP_OR(node, display_name, "")
static const char *const layer_names[] = {
    DT_FOREACH_CHILD_SEP(DT_INST(0, zmk_keymap), LAYER_NAME, (, ))};

static struct k_spinlock lock;
static struct screen_status current;

// The panel is 160x68 but mounted in portrait, and LVGL can't rotate a 1-bit display. So draw
// upright on a hidden canvas, then copy it rotated to the visible one.
static lv_obj_t *upright;
static lv_obj_t *panel;
static lv_color_t upright_buf[SCREEN_W * SCREEN_H];
static lv_color_t panel_buf[SCREEN_H * SCREEN_W];

static void redraw(void) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    struct screen_status s = current;
    k_spin_unlock(&lock, key);

    const char *name = s.valid && s.layer < ARRAY_SIZE(layer_names) ? layer_names[s.layer] : "--";

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    draw_left_screen(upright, &(struct left_screen){
                                  .layer = name,
                                  .slot = s.profile,
                                  .link = s.link,
                                  .battery_left = s.battery_left ? s.battery_left : -1,
                                  .battery_right = s.battery_right ? s.battery_right : -1,
                              });
#else
    draw_right_screen(upright, s.valid ? s.layer : -1, name);
#endif

    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            panel_buf[x * SCREEN_H + SCREEN_H - 1 - y] = upright_buf[y * SCREEN_W + x];
        }
    }
    lv_obj_invalidate(panel);
}

static void redraw_work_cb(struct k_work *work) {
    if (panel != NULL) {
        redraw();
    }
}
static K_WORK_DEFINE(redraw_work, redraw_work_cb);

void screen_status_set(struct screen_status status) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    current = status;
    k_spin_unlock(&lock, key);

    if (zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &redraw_work);
    }
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    upright = lv_canvas_create(screen);
    lv_canvas_set_buffer(upright, upright_buf, SCREEN_W, SCREEN_H, LV_IMG_CF_TRUE_COLOR);
    lv_obj_add_flag(upright, LV_OBJ_FLAG_HIDDEN);

    panel = lv_canvas_create(screen);
    lv_canvas_set_buffer(panel, panel_buf, SCREEN_H, SCREEN_W, LV_IMG_CF_TRUE_COLOR);
    lv_obj_align(panel, LV_ALIGN_TOP_LEFT, 0, 0);
    redraw();

    return screen;
}
