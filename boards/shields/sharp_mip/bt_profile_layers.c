/*
 * Basislayer volgt het actieve Bluetooth-profiel.
 *
 * Config in de keymap (alleen de Sofle gebruikt dit):
 *
 *     bt_profile_layers {
 *         compatible = "zmk,bt-profile-layers";
 *         layers = <MAC WIN>;   // profiel 0 -> MAC, profiel 1 -> WIN
 *     };
 *
 * Bij een wissel naar profiel i worden de andere layers uit de lijst
 * uitgezet en layers[i] aangezet. ZMK stuurt zmk_ble_active_profile_changed
 * ook bij elke (her)verbinding van het actieve profiel; daarom wordt alleen
 * geschakeld als de index echt verandert, zodat een handmatige &to 0 / &to 1
 * blijft staan tot de volgende profielwissel. Na een herstart telt de eerste
 * verbinding als wissel, zodat de juiste layer meteen actief is.
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_bt_profile_layers

#include <zephyr/kernel.h>
#include <zmk/event_manager.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) && IS_ENABLED(CONFIG_ZMK_BLE) &&                      \
    (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/keymap.h>
#include <zmk/events/ble_active_profile_changed.h>

static const uint8_t profile_layers[] = DT_INST_PROP(0, layers);

static int last_index = -1;

static int bt_profile_layers_listener(const zmk_event_t *eh) {
    const struct zmk_ble_active_profile_changed *ev = as_zmk_ble_active_profile_changed(eh);
    if (ev == NULL || ev->index == last_index) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    last_index = ev->index;

    if (ev->index >= ARRAY_SIZE(profile_layers)) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    uint8_t target = profile_layers[ev->index];
    LOG_DBG("BT profile %d -> layer %d", ev->index, target);

    for (size_t i = 0; i < ARRAY_SIZE(profile_layers); i++) {
        uint8_t layer = profile_layers[i];
        if (layer != target && layer != zmk_keymap_layer_default() &&
            zmk_keymap_layer_active(layer)) {
            zmk_keymap_layer_deactivate(layer);
        }
    }
    if (target != zmk_keymap_layer_default() && !zmk_keymap_layer_active(target)) {
        zmk_keymap_layer_activate(target);
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(bt_profile_layers, bt_profile_layers_listener);
ZMK_SUBSCRIPTION(bt_profile_layers, zmk_ble_active_profile_changed);

#endif
