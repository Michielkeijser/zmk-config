/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 * Rechterscherm (peripheral), staand 68 x 160:
 * - basislaag: batterij + verbinding, spiekbrief van de layers, modus MAC/WIN;
 * - een vastgehouden layer: titelbalk en de legenda van de rechterhand, met
 *   Shift de Shift-varianten en een pijltje in de titelbalk.
 * De layer-state komt van de linkerhelft via layer_sync.c.
 */

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>

#include "peripheral_status.h"
#include "draw.h"
#include "legend.h"
#include "../layer_sync.h"

/* Layer-index van de Windows-basislaag in config/sofle_choc_pro.keymap. */
#define WIN_LAYER 1

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct peripheral_status_state {
    bool connected;
};

struct layer_sync_state {
    uint32_t layers;
    bool shift;
};

static uint8_t highest_layer(uint32_t layers) {
    return layers ? 31 - __builtin_clz(layers) : 0;
}

static void draw_screen(struct zmk_widget_status *widget) {
    const struct status_state *state = &widget->state;
    struct portrait p;

    portrait_begin(&p, widget->obj, widget->cbuf, widget->cbuf2, widget->cbuf3);

    draw_battery(p.canvas[0], state);
    portrait_text(&p, 0, 0, CANVAS_SIZE, 16, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT,
                  LVGL_FOREGROUND, state->connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    uint8_t index = highest_layer(state->layers);
    bool win = state->layers & BIT(WIN_LAYER);
    const struct layer_legend *legend = layer_legend_get(index);

    if (!LAYER_LEGENDS_ENABLED) {
        /* Ander bord zonder layer-relay: alleen de status bovenin. */
    } else if (index <= WIN_LAYER || legend == NULL) {
        portrait_bar(&p, 18, "LAYERS", LV_TEXT_ALIGN_LEFT, false);
        portrait_overview(&p, 32, layer_overview, LAYER_OVERVIEW_COUNT);
        portrait_bar(&p, 142, win ? "WIN" : "MAC", LV_TEXT_ALIGN_CENTER, false);
    } else {
        bool shift = state->shift && layer_legend_has_shift(legend);
        portrait_bar(&p, 18, legend->title, LV_TEXT_ALIGN_LEFT, shift);
        portrait_key_lines(&p, 32, legend->right, LEGEND_MAX_LINES,
                           shift ? legend->right_shift : NULL, LEGEND_MAX_SHIFT);
    }

    portrait_end(&p);
}

static void set_battery_status(struct zmk_widget_status *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    widget->state.battery = state.level;

    draw_screen(widget);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    return (struct battery_status_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)

ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

static struct peripheral_status_state get_state(const zmk_event_t *_eh) {
    return (struct peripheral_status_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void set_connection_status(struct zmk_widget_status *widget,
                                  struct peripheral_status_state state) {
    widget->state.connected = state.connected;

    /* Zonder verbinding is de laatst ontvangen layer niet meer betrouwbaar. */
    if (!state.connected) {
        widget->state.layers = BIT(0);
        widget->state.shift = false;
    }

    draw_screen(widget);
}

static void output_status_update_cb(struct peripheral_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_connection_status(widget, state); }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            output_status_update_cb, get_state)
ZMK_SUBSCRIPTION(widget_peripheral_status, zmk_split_peripheral_status_changed);

static struct layer_sync_state layer_sync_get_state(const zmk_event_t *eh) {
    const struct zmk_layer_sync_changed *ev = as_zmk_layer_sync_changed(eh);
    return (struct layer_sync_state){
        .layers = (ev != NULL) ? ev->state : BIT(0),
        .shift = (ev != NULL) && (ev->flags & LAYER_SYNC_FLAG_SHIFT),
    };
}

static void layer_sync_update_cb(struct layer_sync_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        if (widget->state.layers != state.layers || widget->state.shift != state.shift) {
            widget->state.layers = state.layers;
            widget->state.shift = state.shift;
            draw_screen(widget);
        }
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_sync, struct layer_sync_state, layer_sync_update_cb,
                            layer_sync_get_state)
ZMK_SUBSCRIPTION(widget_layer_sync, zmk_layer_sync_changed);

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 160, 68);
    portrait_create_canvases(widget->obj, widget->cbuf, widget->cbuf2, widget->cbuf3);

    widget->state.layers = BIT(0);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_peripheral_status_init();
    widget_layer_sync_init();

    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
