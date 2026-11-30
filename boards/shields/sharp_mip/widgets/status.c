/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 * Linkerscherm (central), staand 68 x 160:
 * - basislaag (Mac/Win): batterij + verbinding, grote layernaam, wat de
 *   draaiknoppen doen, een rij modifiers (Caps, Shift, Cmd/Win, Ctrl, Alt;
 *   gevuld = actief) en de Bluetooth-profielen;
 * - een vastgehouden layer: titelbalk, knoppen en de legenda van de
 *   linkerhand (zie legend.h); met Shift de Shift-varianten en een pijltje
 *   in de titelbalk.
 */

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include "status.h"
#include "draw.h"
#include "legend.h"
#include "../layer_sync.h"
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
#include <zmk/hid_indicators.h>
#include <zmk/events/hid_indicators_changed.h>
#endif

/* Layer-index van de Windows-basislaag in config/sofle_choc_pro.keymap. */
#define WIN_LAYER 1

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct output_status_state {
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
};

struct layer_status_state {
    zmk_keymap_layer_index_t index;
    const char *label;
    bool win;
};

static void draw_status_bar(struct portrait *p, const struct status_state *state) {
    draw_battery(p->canvas[0], state);

    char output_text[10] = {};

    switch (state->selected_endpoint.transport) {
    case ZMK_TRANSPORT_USB:
        strcat(output_text, LV_SYMBOL_USB);
        break;
    case ZMK_TRANSPORT_BLE:
        if (state->active_profile_bonded) {
            if (state->active_profile_connected) {
                strcat(output_text, LV_SYMBOL_WIFI);
            } else {
                strcat(output_text, LV_SYMBOL_CLOSE);
            }
        } else {
            strcat(output_text, LV_SYMBOL_SETTINGS);
        }
        break;
    }

    portrait_text(p, 0, 0, CANVAS_SIZE, 16, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT,
                  LVGL_FOREGROUND, output_text);
}

/* Vijf Bluetooth-profielen als compacte rij hokjes; het actieve is gevuld. */
static void draw_profiles(struct portrait *p, int y, const struct status_state *state) {
    for (int i = 0; i < 5; i++) {
        int x = 2 + i * 13;
        bool selected = i == state->active_profile_index;
        char label[2];
        snprintf(label, sizeof(label), "%d", i + 1);

        portrait_rect(p, x, y, 12, 12, LVGL_FOREGROUND);
        if (!selected) {
            portrait_rect(p, x + 1, y + 1, 10, 10, LVGL_BACKGROUND);
        }
        portrait_text(p, x + 2, y + 2, 8, 8, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT,
                      selected ? LVGL_BACKGROUND : LVGL_FOREGROUND, label);
    }
}

/*
 * Modifier-pictogrammen van 7 x 7 px, per rij een byte (bit 7 = links).
 * Volgorde: Caps Lock, Shift, Cmd, Ctrl, Alt; plus Windows-logo voor Cmd in Win.
 */
static const uint8_t icon_caps[7] = {0x10, 0x38, 0x7C, 0x38, 0x38, 0x00, 0x38};
static const uint8_t icon_shift[7] = {0x10, 0x28, 0x44, 0xEE, 0x28, 0x28, 0x38};
static const uint8_t icon_cmd[7] = {0x44, 0xAA, 0x7C, 0x28, 0x7C, 0xAA, 0x44};
static const uint8_t icon_ctrl[7] = {0x00, 0x00, 0x10, 0x28, 0x44, 0x82, 0x00};
static const uint8_t icon_alt[7] = {0x00, 0xCE, 0x20, 0x10, 0x0E, 0x00, 0x00};
static const uint8_t icon_win[7] = {0xEE, 0xEE, 0xEE, 0x00, 0xEE, 0xEE, 0xEE};

static void draw_icon(struct portrait *p, int x, int y, const uint8_t *rows, lv_color_t color) {
    for (int r = 0; r < 7; r++) {
        int run_start = -1;
        for (int c = 0; c <= 7; c++) {
            bool on = c < 7 && (rows[r] & (0x80 >> c));
            if (on && run_start < 0) {
                run_start = c;
            } else if (!on && run_start >= 0) {
                portrait_rect(p, x + run_start, y + r, c - run_start, 1, color);
                run_start = -1;
            }
        }
    }
}

/* Rij van vijf vakjes; een actieve modifier is gevuld. */
static void draw_modifiers(struct portrait *p, int y, const struct status_state *state) {
    const uint8_t *icons[5] = {icon_caps, icon_shift, state->win ? icon_win : icon_cmd,
                               icon_ctrl, icon_alt};
    bool active[5] = {
        state->caps,
        (state->mods & MODS_SHIFT) != 0,
        (state->mods & MODS_GUI) != 0,
        (state->mods & MODS_CTRL) != 0,
        (state->mods & MODS_ALT) != 0,
    };

    for (int i = 0; i < 5; i++) {
        int x = 2 + i * 13;
        portrait_rect(p, x, y, 12, 12, LVGL_FOREGROUND);
        if (!active[i]) {
            portrait_rect(p, x + 1, y + 1, 10, 10, LVGL_BACKGROUND);
        }
        draw_icon(p, x + 3, y + 3, icons[i], active[i] ? LVGL_BACKGROUND : LVGL_FOREGROUND);
    }
}

static void draw_screen(struct zmk_widget_status *widget) {
    const struct status_state *state = &widget->state;
    struct portrait p;

    portrait_begin(&p, widget->obj, widget->cbuf, widget->cbuf2, widget->cbuf3);
    draw_status_bar(&p, state);

    const struct layer_legend *legend = layer_legend_get(state->layer_index);

    if (state->layer_index <= WIN_LAYER || legend == NULL) {
        /* Basislaag: naam, knoppen; onderaan CAPS (alleen als aan) en BT-profielen. */
        const char *name = (state->layer_label != NULL && strlen(state->layer_label) > 0)
                               ? state->layer_label
                               : (state->win ? "Win" : "Mac");
        portrait_text(&p, 0, 19, CANVAS_SIZE, 20, &lv_font_montserrat_18, LV_TEXT_ALIGN_CENTER,
                      LVGL_FOREGROUND, name);
        portrait_rect(&p, 2, 42, CANVAS_SIZE - 4, 1, LVGL_FOREGROUND);

        const struct layer_legend *base = layer_legend_get(state->win ? WIN_LAYER : 0);
        if (base != NULL) {
            portrait_key_lines(&p, 47, base->knobs, 2, NULL, 0);
        }
        portrait_rect(&p, 2, 68, CANVAS_SIZE - 4, 1, LVGL_FOREGROUND);

        draw_modifiers(&p, 133, state);
        draw_profiles(&p, 147, state);
    } else {
        /* Vastgehouden layer: titel, knoppen, legenda linkerhand */
        bool shift = state->shift && layer_legend_has_shift(legend);
        portrait_bar(&p, 18, legend->title, LV_TEXT_ALIGN_LEFT, shift);
        portrait_key_lines(&p, 31, legend->knobs, 2, NULL, 0);
        portrait_rect(&p, 2, 51, CANVAS_SIZE - 4, 1, LVGL_FOREGROUND);
        portrait_key_lines(&p, 53, legend->left, LEGEND_MAX_LINES,
                           shift ? legend->left_shift : NULL, LEGEND_MAX_SHIFT);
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
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);

    return (struct battery_status_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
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

static void set_output_status(struct zmk_widget_status *widget,
                              const struct output_status_state *state) {
    widget->state.selected_endpoint = state->selected_endpoint;
    widget->state.active_profile_index = state->active_profile_index;
    widget->state.active_profile_connected = state->active_profile_connected;
    widget->state.active_profile_bonded = state->active_profile_bonded;

    draw_screen(widget);
}

static void output_status_update_cb(struct output_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_output_status(widget, &state); }
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh) {
    return (struct output_status_state){
        .selected_endpoint = zmk_endpoints_selected(),
        .active_profile_index = zmk_ble_active_profile_index(),
        .active_profile_connected = zmk_ble_active_profile_is_connected(),
        .active_profile_bonded = !zmk_ble_active_profile_is_open(),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);
#endif
#if defined(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif

static void set_layer_status(struct zmk_widget_status *widget, struct layer_status_state state) {
    widget->state.layer_index = state.index;
    widget->state.layer_label = state.label;
    widget->state.win = state.win;

    draw_screen(widget);
}

static void layer_status_update_cb(struct layer_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer_status(widget, state); }
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh) {
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index,
        .label = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index)),
        .win = zmk_keymap_layer_active(zmk_keymap_layer_index_to_id(WIN_LAYER)),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)

ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
struct caps_state {
    bool caps;
};

static void caps_update_cb(struct caps_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        widget->state.caps = state.caps;
        draw_screen(widget);
    }
}

static struct caps_state caps_get_state(const zmk_event_t *eh) {
    /* HID-LED-rapport: bit 1 = Caps Lock. */
    return (struct caps_state){.caps = (zmk_hid_indicators_get_current_profile() & BIT(1)) != 0};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_caps, struct caps_state, caps_update_cb, caps_get_state)
ZMK_SUBSCRIPTION(widget_caps, zmk_hid_indicators_changed);
#endif

struct mods_state {
    uint8_t mods;
};

static uint8_t mods_bits;

static void mods_update_cb(struct mods_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        if (widget->state.mods != state.mods) {
            widget->state.mods = state.mods;
            widget->state.shift = (state.mods & MODS_SHIFT) != 0;
            draw_screen(widget);
        }
    }
}

static struct mods_state mods_get_state(const zmk_event_t *eh) {
    layer_sync_track_mods(eh, &mods_bits);
    return (struct mods_state){.mods = mods_bits};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_mods, struct mods_state, mods_update_cb, mods_get_state)
ZMK_SUBSCRIPTION(widget_mods, zmk_keycode_state_changed);

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 160, 68);
    portrait_create_canvases(widget->obj, widget->cbuf, widget->cbuf2, widget->cbuf3);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_output_status_init();
    widget_layer_status_init();
    widget_mods_init();
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    widget_caps_init();
#endif

    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
