/*
 * Status screen for both halves: active layer on top, Bluetooth profile below.
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>

#include <zmk/display.h>
#include <zmk/display/status_screen.h>

#include "draw.h"
#include "status_screen.h"

// Layer names come from `display-name` in the keymap file, which both halves are built with.
#define LAYER_NAME(node) DT_PROP_OR(node, display_name, "")
static const char *const layer_names[] = {
    DT_FOREACH_CHILD_SEP(DT_INST(0, zmk_keymap), LAYER_NAME, (, ))};

static const char *const profile_state_names[] = {
    [PROFILE_PAIRING] = "Pairing",
    [PROFILE_OFFLINE] = "Offline",
    [PROFILE_LINKED] = "Linked",
};

static struct k_spinlock lock;
static struct screen_status current;

static lv_obj_t *layer_canvas;
static lv_obj_t *profile_canvas;
static lv_color_t layer_buf[CANVAS_SIZE * CANVAS_SIZE];
static lv_color_t profile_buf[CANVAS_SIZE * CANVAS_SIZE];

static void redraw(void) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    struct screen_status s = current;
    k_spin_unlock(&lock, key);

    char layer[16] = "--";
    char profile[8] = "BT -";
    const char *state = "No link";

    if (s.valid) {
        if (s.layer < ARRAY_SIZE(layer_names) && layer_names[s.layer][0] != '\0') {
            snprintf(layer, sizeof(layer), "%s", layer_names[s.layer]);
        } else {
            snprintf(layer, sizeof(layer), "%d", s.layer);
        }
        snprintf(profile, sizeof(profile), "BT %d", s.profile + 1);
        if (s.profile_state < ARRAY_SIZE(profile_state_names)) {
            state = profile_state_names[s.profile_state];
        }
    }

    draw_block(layer_canvas, layer_buf, "Layer", &lv_font_montserrat_14, 8, layer,
               &lv_font_montserrat_18, 28);
    draw_block(profile_canvas, profile_buf, profile, &lv_font_montserrat_26, 10, state,
               &lv_font_montserrat_14, 42);
}

static void redraw_work_cb(struct k_work *work) {
    if (profile_canvas != NULL) {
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

static lv_obj_t *add_canvas(lv_obj_t *screen, lv_color_t *buf, lv_coord_t x) {
    lv_obj_t *canvas = lv_canvas_create(screen);
    lv_canvas_set_buffer(canvas, buf, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, x, 0);
    return canvas;
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    // In portrait, x = 160 is the top edge and x = 0 is the bottom edge.
    layer_canvas = add_canvas(screen, layer_buf, 160 - CANVAS_SIZE);
    profile_canvas = add_canvas(screen, profile_buf, 160 - 2 * CANVAS_SIZE - 8);
    redraw();

    return screen;
}
