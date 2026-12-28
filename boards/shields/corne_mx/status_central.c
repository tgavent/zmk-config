/*
 * Left half: publish the active layer, Bluetooth profile and battery levels to its own screen,
 * and the layer and profile to the right half (which has no access to either) by running the `scrsync` behavior there.
 */

#include <drivers/behavior.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

#include <zmk/battery.h>
#include <zmk/behavior.h>
#include <zmk/ble.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>

#include "os_keys.h"
#include "screens.h"
#include "status_screen.h"

#define DT_DRV_COMPAT zmk_behavior_screen_page

#define SYNC_BEHAVIOR "scrsync"

static bool reference_page;

static void publish(bool force_send) {
    static struct screen_status sent;

    struct screen_status s = {
        .valid = true,
        .layer = zmk_keymap_layer_index_to_id(zmk_keymap_highest_layer_active()),
        .profile = zmk_ble_active_profile_index(),
        .link = zmk_ble_active_profile_is_open()        ? LINK_PAIRING
                : zmk_ble_active_profile_is_connected() ? LINK_LINKED
                                                        : LINK_OFFLINE,
        .pc = target_is_pc(),
        .reference = reference_page,
        .battery_left = zmk_battery_state_of_charge(),
    };
    zmk_split_central_get_peripheral_battery_level(0, &s.battery_right); // 0 if disconnected
    screen_status_set(s);

    // Battery levels stay on this half, so don't use the radio when only those changed.
    if (!force_send && s.layer == sent.layer && s.profile == sent.profile && s.link == sent.link &&
        s.reference == sent.reference && s.pc == sent.pc) {
        return;
    }
    sent = s;

    struct zmk_behavior_binding binding = {
        .behavior_dev = SYNC_BEHAVIOR,
        .param1 = s.layer,
        .param2 = s.profile | (s.link << 8) | (s.reference << 16) | (s.pc << 17),
    };
    struct zmk_behavior_binding_event event = {.timestamp = k_uptime_get()};
    for (int i = 0; i < ZMK_SPLIT_CENTRAL_PERIPHERAL_COUNT; i++) {
        zmk_split_central_invoke_behavior(i, &binding, event, true);
    }
}

// The right half needs the current state whenever it (re)connects, but it can only receive it
// once ZMK has finished service discovery, which has no event. So resend a few times.
static const uint8_t resend_delays_s[] = {1, 2, 5, 10};
static atomic_t resend_step;

static void resend_cb(struct k_work *work) {
    publish(true);

    atomic_val_t next = atomic_inc(&resend_step) + 1;
    if (next < ARRAY_SIZE(resend_delays_s)) {
        k_work_schedule(k_work_delayable_from_work(work), K_SECONDS(resend_delays_s[next]));
    }
}
static K_WORK_DELAYABLE_DEFINE(resend_work, resend_cb);

static void start_resend(void) {
    atomic_set(&resend_step, 0);
    k_work_reschedule(&resend_work, K_SECONDS(resend_delays_s[0]));
}

static void on_connected(struct bt_conn *conn, uint8_t err) {
    if (!err) {
        start_resend();
    }
}
BT_CONN_CB_DEFINE(corne_mx_conn_cb) = {.connected = on_connected};

static int status_init(void) {
    start_resend();
    return 0;
}
SYS_INIT(status_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

// Events arrive on several threads; publish from one.
static void publish_cb(struct k_work *work) { publish(false); }
static K_WORK_DEFINE(publish_work, publish_cb);

static int on_event(const zmk_event_t *eh) {
    k_work_submit(&publish_work);
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(corne_mx_status, on_event);
ZMK_SUBSCRIPTION(corne_mx_status, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(corne_mx_status, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(corne_mx_status, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(corne_mx_status, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(corne_mx_status, zmk_peripheral_battery_state_changed);

// Shortcut: flip the page on both halves.
static int on_flip(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    reference_page = !reference_page;
    k_work_submit(&publish_work);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_flip_released(struct zmk_behavior_binding *binding,
                            struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api screen_page_api = {
    .binding_pressed = on_flip,
    .binding_released = on_flip_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &screen_page_api);

// Typing speed for the dog. ZMK's own WPM counter restarts every 5 s, which would make the dog
// stutter, so keep the times of recent key presses and count the ones in a rolling window.
#define WPM_WINDOW_MS 5000
static uint32_t key_times[64];
static uint32_t key_count;

int typing_wpm(void) {
    uint32_t now = k_uptime_get_32();
    int recent = 0;
    for (int i = 0; i < MIN(key_count, ARRAY_SIZE(key_times)); i++) {
        recent += now - key_times[i] < WPM_WINDOW_MS;
    }
    return recent * (60000 / WPM_WINDOW_MS) / 5; // 5 keys = 1 word
}

uint32_t typing_idle_ms(void) {
    uint32_t last = key_count ? key_times[(key_count - 1) % ARRAY_SIZE(key_times)] : 0;
    return k_uptime_get_32() - last;
}

static int on_key(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev != NULL && ev->state) {
        key_times[key_count % ARRAY_SIZE(key_times)] = k_uptime_get_32();
        key_count++;
        screen_wake();
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(corne_mx_typing, on_key);
ZMK_SUBSCRIPTION(corne_mx_typing, zmk_keycode_state_changed);
