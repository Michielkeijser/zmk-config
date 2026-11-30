/*
 * Layer-relay van de linkerhelft (central) naar de rechterhelft (peripheral).
 *
 * ZMK v0.3 stuurt de layer-state niet naar de peripheral. Wel kan de central
 * een behavior op de peripheral laten uitvoeren
 * (zmk_split_central_invoke_behavior). Daarom:
 * - central: bij elke layer- of Shift-wissel (en elke 30 s, voor herverbinden)
 *   wordt de behavior "lsync" aangeroepen met param1 = layer-bitmasker en
 *   param2 = vlaggen (LAYER_SYNC_FLAG_SHIFT);
 * - peripheral: die behavior zet het bitmasker om in een
 *   zmk_layer_sync_changed-event waar het scherm op luistert.
 *
 * De behavior-node staat in config/sofle_choc_pro.keymap (lsync).
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_behavior_layer_sync

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include "layer_sync.h"

ZMK_EVENT_IMPL(zmk_layer_sync_changed);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int lsync_pressed(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
#if IS_ENABLED(CONFIG_ZMK_SPLIT) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    raise_zmk_layer_sync_changed(
        (struct zmk_layer_sync_changed){.state = binding->param1, .flags = binding->param2});
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}

static int lsync_released(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api lsync_driver_api = {
    .binding_pressed = lsync_pressed,
    .binding_released = lsync_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &lsync_driver_api);

#if IS_ENABLED(CONFIG_ZMK_SPLIT) && IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

#include <zmk/keymap.h>
#include <zmk/split/central.h>
#include <zmk/events/layer_state_changed.h>

#define LSYNC_RETRY_MS 1000
#define LSYNC_REFRESH_MS 30000

static uint8_t shift_bits;

static void lsync_send(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(lsync_work, lsync_send);

static void lsync_send(struct k_work *work) {
    struct zmk_behavior_binding binding = {
        .behavior_dev = DEVICE_DT_NAME(DT_DRV_INST(0)),
        .param1 = (uint32_t)zmk_keymap_layer_state(),
        .param2 = shift_bits ? LAYER_SYNC_FLAG_SHIFT : 0,
    };
    struct zmk_behavior_binding_event event = {
        .position = 0,
        .timestamp = k_uptime_get(),
    };

    /* Sofle is een split met een peripheral: bron 0. */
    int err = zmk_split_central_invoke_behavior(0, &binding, event, true);
    if (err) {
        LOG_DBG("layer sync not sent (%d), retrying", err);
    }

    k_work_reschedule(&lsync_work, K_MSEC(err ? LSYNC_RETRY_MS : LSYNC_REFRESH_MS));
}

static int lsync_listener(const zmk_event_t *eh) {
    if (as_zmk_keycode_state_changed(eh) != NULL) {
        /* Alleen versturen als Shift echt wisselt, niet bij elke toets. */
        if (!layer_sync_track_shift(eh, &shift_bits)) {
            return ZMK_EV_EVENT_BUBBLE;
        }
    }
    k_work_reschedule(&lsync_work, K_NO_WAIT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(layer_sync, lsync_listener);
ZMK_SUBSCRIPTION(layer_sync, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(layer_sync, zmk_keycode_state_changed);

static int lsync_init(void) {
    k_work_reschedule(&lsync_work, K_SECONDS(3));
    return 0;
}

SYS_INIT(lsync_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

#endif /* central */

#endif /* DT_HAS_COMPAT_STATUS_OKAY */
