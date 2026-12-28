/*
 * Puts the designs in home.c and screens.c on the nice!view. Two pages, flipped by &scrpage:
 *   Home:      the dog on the left half, a landscape on the right half
 *   Reference: status on the left half, layer cheat sheet on the right half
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

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
static int mood = DOG_SIT;
static int frame;
#endif

static void redraw(void) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    struct screen_status s = current;
    k_spin_unlock(&lock, key);

    const char *name = s.valid && s.layer < ARRAY_SIZE(layer_names) ? layer_names[s.layer] : "--";

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    struct left_screen left = {
        .layer = name,
        .slot = s.profile,
        .link = s.link,
        .battery_left = s.battery_left ? s.battery_left : -1,
        .battery_right = s.battery_right ? s.battery_right : -1,
    };
    if (s.reference) {
        draw_left_screen(upright, &left);
    } else {
        draw_dog_screen(upright, mood, frame, &left);
    }
#else
    // Holding any layer shows its cheat sheet, whichever page is on.
    if (s.valid && !s.reference && s.layer == 0) {
        draw_art_screen(upright);
    } else {
        draw_right_screen(upright, s.valid ? s.layer : -1, name, s.pc);
    }
#endif

    bool changed = false;
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            lv_color_t *to = &panel_buf[x * SCREEN_H + SCREEN_H - 1 - y];
            lv_color_t from = upright_buf[y * SCREEN_W + x];
            changed |= to->full != from.full;
            *to = from;
        }
    }
    if (changed) {
        lv_obj_invalidate(panel);
        if (lv_scr_act() == lv_obj_get_screen(panel)) {
            lv_refr_now(NULL); // the regular display tick is slow, see corne_mx.conf
        }
    }
}

static void redraw_work_cb(struct k_work *work) {
    if (panel != NULL) {
        redraw();
    }
}
static K_WORK_DEFINE(redraw_work, redraw_work_cb);

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

#define SLEEP_AFTER_MS 30000
#define MOOD_MIN_MS 1000 // don't flicker between gaits

static int wanted_mood(void) {
    int wpm = typing_wpm();
    if (typing_idle_ms() > SLEEP_AFTER_MS) {
        return DOG_SLEEP;
    }
    return wpm == 0 ? DOG_SIT : wpm < 40 ? DOG_WALK : wpm < 75 ? DOG_RUN : DOG_ZOOM;
}

// Runs on the display queue, like all drawing.
static void animate_cb(struct k_work *work) {
    static const uint16_t frame_ms[DOG_MOODS] = {700, 300, 220, 130, 90};
    static uint32_t mood_since;

    int next = wanted_mood();
    if (next != mood && k_uptime_get_32() - mood_since >= MOOD_MIN_MS) {
        mood = next;
        mood_since = k_uptime_get_32();
        frame = 0;
    } else {
        frame = (frame + 1) % DOG_FRAMES;
    }
    if (current.reference) {
        return; // nothing to animate until the page flips back
    }
    redraw();
    if (mood == DOG_SLEEP) {
        return; // still picture: no more wake-ups until screen_wake()
    }
    k_work_schedule_for_queue(zmk_display_work_q(), k_work_delayable_from_work(work),
                              K_MSEC(frame_ms[mood]));
}
static K_WORK_DELAYABLE_DEFINE(animate_work, animate_cb);

void screen_wake(void) {
    if (zmk_display_is_initialized()) {
        // Does nothing if the next frame is already scheduled.
        k_work_schedule_for_queue(zmk_display_work_q(), &animate_work, K_NO_WAIT);
    }
}

#endif // left half

void screen_status_set(struct screen_status status) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    current = status;
    k_spin_unlock(&lock, key);

    if (zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &redraw_work);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
        if (!status.reference) {
            screen_wake();
        }
#endif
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

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    k_work_schedule_for_queue(zmk_display_work_q(), &animate_work, K_MSEC(500));
#endif

    return screen;
}
