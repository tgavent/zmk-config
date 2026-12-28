/*
 * Left half: keys that send different shortcuts to the PC and to Apple devices.
 */

#include <drivers/behavior.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>

#include <dt-bindings/zmk/keys.h>
#include <zmk/behavior.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/matrix.h>

#include "os_keys.h"

#define PC_SLOT 0

bool target_is_pc(void) {
    return zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB ||
           zmk_ble_active_profile_index() == PC_SLOT;
}

// App switcher: the modifier stays down between taps, so repeated taps step through the apps.
static uint32_t switch_mod; // 0 = switcher not open

static void close_switcher(void) {
    if (switch_mod != 0) {
        uint32_t mod = switch_mod;
        switch_mod = 0;
        raise_zmk_keycode_state_changed_from_encoded(mod, false, k_uptime_get());
    }
}

static int switch_pressed(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    if (switch_mod == 0) {
        switch_mod = target_is_pc() ? LALT : LGUI;
        raise_zmk_keycode_state_changed_from_encoded(switch_mod, true, event.timestamp);
    }
    raise_zmk_keycode_state_changed_from_encoded(TAB, true, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int switch_released(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    raise_zmk_keycode_state_changed_from_encoded(TAB, false, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_layer_change(const zmk_event_t *eh) {
    const struct zmk_layer_state_changed *ev = as_zmk_layer_state_changed(eh);
    if (ev != NULL && !ev->state) {
        close_switcher();
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(corne_mx_switcher, on_layer_change);
ZMK_SUBSCRIPTION(corne_mx_switcher, zmk_layer_state_changed);

// What each key sent, so it releases the same thing even if the device changed meanwhile.
static uint32_t sent[ZMK_KEYMAP_LEN];

static int os_key_pressed(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    close_switcher();
    uint32_t key = target_is_pc() ? binding->param2 : binding->param1;
    if (event.position < ARRAY_SIZE(sent)) {
        sent[event.position] = key;
    }
    return raise_zmk_keycode_state_changed_from_encoded(key, true, event.timestamp);
}

static int os_key_released(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    uint32_t key = event.position < ARRAY_SIZE(sent) ? sent[event.position] : binding->param1;
    return raise_zmk_keycode_state_changed_from_encoded(key, false, event.timestamp);
}

#define API(name, pressed, released)                                                               \
    static const struct behavior_driver_api name = {                                               \
        .binding_pressed = pressed,                                                                \
        .binding_released = released,                                                              \
        IF_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA,                                                   \
                   (.get_parameter_metadata = zmk_behavior_get_empty_param_metadata, ))}

API(os_key_api, os_key_pressed, os_key_released);
API(switch_api, switch_pressed, switch_released);

#define DT_DRV_COMPAT zmk_behavior_os_key
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &os_key_api);
#undef DT_DRV_COMPAT

#define DT_DRV_COMPAT zmk_behavior_app_switch
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &switch_api);
