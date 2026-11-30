/*
 * Tekenhulp voor het staande scherm (68 x 160).
 *
 * Het scherm bestaat uit drie gedraaide canvassen van 68 x 68:
 * staand y 0-67 (boven), 68-135 (midden) en 136-159 (onder, deels zichtbaar).
 * Deze helpers nemen een staande y-coordinaat en tekenen op elk canvas
 * waar het element overheen valt.
 *
 * Kleuren: LVGL_FOREGROUND is wat op het scherm licht oplicht, LVGL_BACKGROUND
 * de (zwarte) achtergrond.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <lvgl.h>
#include "util.h"

#define PORTRAIT_CANVASES 3
#define PORTRAIT_HEIGHT 160

struct portrait {
    lv_obj_t *canvas[PORTRAIT_CANVASES];
    lv_color_t *buf[PORTRAIT_CANVASES];
};

void portrait_begin(struct portrait *p, lv_obj_t *widget_obj, lv_color_t *b0, lv_color_t *b1,
                    lv_color_t *b2);
void portrait_end(struct portrait *p);
void portrait_rect(struct portrait *p, int x, int y, int w, int h, lv_color_t color);
void portrait_text(struct portrait *p, int x, int y, int w, int h, const lv_font_t *font,
                   lv_text_align_t align, lv_color_t color, const char *text);
/* Gevulde titelbalk (11 px) met tekst; shift = pijltje omhoog rechts in de balk. */
void portrait_bar(struct portrait *p, int y, const char *text, lv_text_align_t align, bool shift);
/*
 * Legendaregels "TOETS actie" vanaf y: toets in een vakje, actie erachter.
 * Regelafstand 10 px als het past, anders 9. overrides (mag NULL): regels met
 * dezelfde toets vervangen de normale regel.
 */
void portrait_key_lines(struct portrait *p, int y, const char *const *lines, int max_lines,
                        const char *const *overrides, int max_overrides);
/* Layer-overzicht: per regel de naam in een vakje en de uitleg eronder. */
void portrait_overview(struct portrait *p, int y, const char *const (*items)[2], int count);
/* Init voor een staand scherm van drie canvassen (posities hangen af van rotatie). */
void portrait_create_canvases(lv_obj_t *obj, lv_color_t *b0, lv_color_t *b1, lv_color_t *b2);
