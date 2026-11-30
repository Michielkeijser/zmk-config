/*
 * Layer-relay van de linkerhelft (central) naar de rechterhelft (peripheral),
 * zodat het rechterscherm de actieve layer kan tonen.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>
#include <zmk/event_manager.h>

/* Op de peripheral: nieuwe layer-state (bitmasker) ontvangen van de central. */
struct zmk_layer_sync_changed {
    uint32_t state;
};

ZMK_EVENT_DECLARE(zmk_layer_sync_changed);
