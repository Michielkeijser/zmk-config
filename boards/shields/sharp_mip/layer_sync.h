/*
 * Layer-relay van de linkerhelft (central) naar de rechterhelft (peripheral),
 * zodat het rechterscherm de actieve layer en Shift kan tonen.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/sys/util.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>

#define LAYER_SYNC_FLAG_SHIFT BIT(0)

/* Op de peripheral: nieuwe layer-state (bitmasker) en vlaggen ontvangen. */
struct zmk_layer_sync_changed {
    uint32_t state;
    uint32_t flags;
};

ZMK_EVENT_DECLARE(zmk_layer_sync_changed);

/* HID-codes van de Shift-toetsen (usage page Keyboard). */
#define LAYER_SYNC_USAGE_PAGE_KEYBOARD 0x07
#define LAYER_SYNC_KEY_LEFT_SHIFT 0xE1
#define LAYER_SYNC_KEY_RIGHT_SHIFT 0xE5

/*
 * Werkt de Shift-status bij met een keycode-event. Alleen echt ingedrukte
 * Shift-toetsen tellen, niet de Shift die in bv. LS(Z) zit. bits: bit 0 =
 * links, bit 1 = rechts. Geeft true als de status veranderde.
 */
static inline bool layer_sync_track_shift(const zmk_event_t *eh, uint8_t *bits) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL || ev->usage_page != LAYER_SYNC_USAGE_PAGE_KEYBOARD) {
        return false;
    }

    uint8_t bit;
    if (ev->keycode == LAYER_SYNC_KEY_LEFT_SHIFT) {
        bit = BIT(0);
    } else if (ev->keycode == LAYER_SYNC_KEY_RIGHT_SHIFT) {
        bit = BIT(1);
    } else {
        return false;
    }

    uint8_t before = *bits;
    if (ev->state) {
        *bits |= bit;
    } else {
        *bits &= ~bit;
    }
    return *bits != before;
}

/*
 * Werkt een bitmasker van ingedrukte modifiers bij (bit 0-7 = LCtrl, LShift,
 * LAlt, LGui, RCtrl, RShift, RAlt, RGui, zoals in het HID-rapport). Alleen
 * echt ingedrukte modifier-toetsen tellen. Geeft true als het masker veranderde.
 */
static inline bool layer_sync_track_mods(const zmk_event_t *eh, uint8_t *mods) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL || ev->usage_page != LAYER_SYNC_USAGE_PAGE_KEYBOARD || ev->keycode < 0xE0 ||
        ev->keycode > 0xE7) {
        return false;
    }

    uint8_t bit = BIT(ev->keycode - 0xE0);
    uint8_t before = *mods;
    if (ev->state) {
        *mods |= bit;
    } else {
        *mods &= ~bit;
    }
    return *mods != before;
}

#define MODS_CTRL (BIT(0) | BIT(4))
#define MODS_SHIFT (BIT(1) | BIT(5))
#define MODS_ALT (BIT(2) | BIT(6))
#define MODS_GUI (BIT(3) | BIT(7))
