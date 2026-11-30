/*
 * Legenda's per layer voor de Sofle Choc Pro-schermen.
 *
 * Elk scherm toont wat zijn eigen hand doet op de layer die je vasthoudt:
 * links (central) de linkerhand + wat de knoppen doen, rechts (peripheral)
 * de rechterhand. Regels zijn max. 8 tekens (unscii_8 op 68 px breed).
 *
 * Index = layer-index uit config/sofle_choc_pro.keymap:
 * 0 Mac, 1 Win, 2 lower, 3 raise, 4 adjust, 5 cockpit.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <zephyr/devicetree.h>

/* Alleen de Sofle-keymap heeft de lsync-node; andere borden tonen geen legenda. */
#define LAYER_LEGENDS_ENABLED DT_HAS_COMPAT_STATUS_OKAY(zmk_behavior_layer_sync)

#define LEGEND_MAX_LINES 14

struct layer_legend {
    const char *title;
    const char *knobs[2];
    const char *left[LEGEND_MAX_LINES];
    const char *right[LEGEND_MAX_LINES];
};

static const struct layer_legend layer_legends[] = {
    [0] = {
        .title = "MAC",
        .knobs = {"L VOLUME", "R SCROLL"},
    },
    [1] = {
        .title = "WIN",
        .knobs = {"L VOLUME", "R SCROLL"},
    },
    [2] = {
        .title = "LOWER",
        .knobs = {"L UNDO", "R WORD"},
        .left = {"Esc Stud", "1 Bri-", "2 Bri+", "3 Expose", "4 Search", "5 F5", "B [",
                 "Enc WIN"},
        .right = {"6 F6", "7 Prev", "8 Play", "9 Next", "0 Mute", "- Lock", "IJKL arr",
                  "U LClk", "O RClk", "BS =", "N ]", "Enc MAC"},
    },
    [3] = {
        .title = "RAISE",
        .knobs = {"L TRACK", "R SCREEN"},
        .left = {"1-5 F1-5", "Q Ins", "W PrtSc", "E Menu", "ASD mods", "G Caps", "Z Undo",
                 "X Cut", "C Copy", "V Paste"},
        .right = {"F6-F12", "Y PgUp", "H PgDn", "IJKL arr", "U LClk", "O RClk", "P 0",
                  "; Del"},
    },
    [4] = {
        .title = "ADJUST",
        .knobs = {"L HUE", "R BRIGHT"},
        .left = {"1-5 BT", "Esc BTcl", "Tab Powr", "QW Hue", "ER Sat", "AS Bri", "T Effect",
                 "G RGB", "Sh Boot"},
        .right = {"6 BTclr*", "IJKL mou", "U LClk", "O RClk", "\\ Boot"},
    },
    [5] = {
        .title = "COCKPIT",
        .knobs = {"L TABS", "R SCRLBK"},
        .left = {"C Cheats", "B Loot", "F Grab", "A PickIP", "S SaveLg", "D Domain", "E Enum",
                 "W Wkspc", "R Resize", "Z Zoom", "X CopyMd", "Spc Qsel"},
        .right = {"I SetIP", "Y CopyIP", "U URL", "HJKL nav", "N NewWS", "M Check", "O Opac",
                  "P Tools", "- SplitD", "\\ SplitR", "/ Help", "Enc Zoom"},
    },
};

/* Spiekbrief op het rechterscherm in de basislaag. */
static const char *const layer_overview[] = {
    "LOWER", " nav+med", "RAISE", " F+edit", "ADJUST", " BT+RGB", "COCKPIT", " wezterm",
};

#define LAYER_LEGEND_COUNT (sizeof(layer_legends) / sizeof(layer_legends[0]))
#define LAYER_OVERVIEW_COUNT (sizeof(layer_overview) / sizeof(layer_overview[0]))

static inline const struct layer_legend *layer_legend_get(uint8_t index) {
    if (!LAYER_LEGENDS_ENABLED || index >= LAYER_LEGEND_COUNT) {
        return NULL;
    }
    return &layer_legends[index];
}
