/*
 * Legenda's per layer voor de Sofle Choc Pro-schermen.
 *
 * Elk scherm toont wat zijn eigen hand doet op de layer die je vasthoudt:
 * links (central) de linkerhand + wat de knoppen doen, rechts (peripheral)
 * de rechterhand. Elke regel is "TOETS actie": de toets wordt in een vakje
 * getekend, de actie erachter. Volgorde = toetsrijen van boven naar onder.
 *
 * *_shift: alleen de regels die veranderen als Shift ingedrukt is. Een regel
 * met dezelfde toets vervangt de normale regel.
 *
 * Index = layer-index uit config/sofle_choc_pro.keymap:
 * 0 Mac, 1 Win, 2 lower, 3 raise, 4 adjust, 5 cockpit.
 *
 * Breedte: 1-teken-toets -> actie max. 7 tekens, 2 -> 6, 3 -> 5, 4 -> 4.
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
#define LEGEND_MAX_SHIFT 4

struct layer_legend {
    const char *title;
    const char *knobs[2];
    const char *left[LEGEND_MAX_LINES];
    const char *right[LEGEND_MAX_LINES];
    const char *left_shift[LEGEND_MAX_SHIFT];
    const char *right_shift[LEGEND_MAX_SHIFT];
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
        .left = {"Esc Stud", "1 Bri-", "2 Bri+", "3 Expose", "4 Search", "5 F5", "Q RClk",
                 "E LClk", "WASD Arrw", "Enc Win"},
        .left_shift = {"WASD Sel"},
        .right = {"6 F6", "7 Prev", "8 Play", "9 Next", "0 Mute", "- Lock", "BS =", "N [",
                  "M ]", "\\ Stud", "Enc Mac"},
        .right_shift = {"BS +", "N {", "M }"},
    },
    [3] = {
        .title = "RAISE",
        .knobs = {"L TRACK", "R SCREEN"},
        .left = {"1-5 F1-5", "Q Ins", "W PrtSc", "E Menu", "A Alt", "S Ctrl", "D Shift",
                 "G Caps", "Z Undo", "X Cut", "C Copy", "V Paste"},
        .right = {"6+ F6-12", "Y PgUp", "U LClk", "O RClk", "P 0", "IJKL Arrw", "H PgDn",
                  "; Del"},
        .right_shift = {"IJKL Sel", "P )"},
    },
    [4] = {
        .title = "ADJUST",
        .knobs = {"L HUE", "R BRIGHT"},
        .left = {"Esc Clr", "1-5 BT", "Tab Pwr", "QW Hue", "ER Sat", "T Effect", "AS Bri",
                 "G RGB", "Sh Boot"},
        .right = {"6 ClrAll", "U LClk", "O RClk", "IJKL Mous", "\\ Boot"},
    },
    [5] = {
        .title = "COCKPIT",
        .knobs = {"L TABS", "R SCRLBK"},
        .left = {"W Wkspc", "E Enum", "R Resize", "A PickIP", "S SaveLog", "D Domain", "F Grab",
                 "Z Zoom", "X Copy", "C Cheats", "B Loot", "Spc Pick"},
        .right = {"- SplitD", "Y CopyIP", "U URL", "I SetIP", "O Opac", "P Tools", "HJKL Nav",
                  "N NewWS", "M Check", "/ Help", "\\ SplitR", "Enc Zoom"},
    },
};

/* Spiekbrief op het rechterscherm in de basislaag: naam + uitleg. */
static const char *const layer_overview[][2] = {
    {"LOWER", "nav+med"},
    {"RAISE", "F+edit"},
    {"ADJUST", "BT+RGB"},
    {"COCKPIT", "WezTerm"},
};

#define LAYER_LEGEND_COUNT (sizeof(layer_legends) / sizeof(layer_legends[0]))
#define LAYER_OVERVIEW_COUNT (sizeof(layer_overview) / sizeof(layer_overview[0]))

static inline const struct layer_legend *layer_legend_get(uint8_t index) {
    if (!LAYER_LEGENDS_ENABLED || index >= LAYER_LEGEND_COUNT) {
        return NULL;
    }
    return &layer_legends[index];
}

static inline bool layer_legend_has_shift(const struct layer_legend *legend) {
    return legend != NULL && (legend->left_shift[0] != NULL || legend->right_shift[0] != NULL);
}
