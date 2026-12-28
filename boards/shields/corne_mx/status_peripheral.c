/*
 * Right half: show the state sent by the left half (see status_central.c).
 */

#define DT_DRV_COMPAT zmk_behavior_screen_sync

#include <drivers/behavior.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>

#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/split_peripheral_status_changed.h>

#include "status_screen.h"

static int on_sync(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    screen_status_set((struct screen_status){
        .valid = true,
        .layer = binding->param1,
        .profile = binding->param2 & 0xff,
        .link = (binding->param2 >> 8) & 0xff,
        .reference = (binding->param2 >> 16) & 1,
        .pc = (binding->param2 >> 17) & 1,
    });
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api screen_sync_api = {.binding_pressed = on_sync};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &screen_sync_api);

static int on_split_status(const zmk_event_t *eh) {
    const struct zmk_split_peripheral_status_changed *ev =
        as_zmk_split_peripheral_status_changed(eh);
    if (ev != NULL && !ev->connected) {
        screen_status_set((struct screen_status){.valid = false}); // don't show stale state
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(corne_mx_split_status, on_split_status);
ZMK_SUBSCRIPTION(corne_mx_split_status, zmk_split_peripheral_status_changed);
