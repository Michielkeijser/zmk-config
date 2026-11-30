/*
 * Tekenhulp voor het staande scherm (68 x 160), zie draw.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include "draw.h"

#define GLYPH_W 8
#define KEY_MAX 8

static bool overlaps(int i, int y, int h) {
    int top = i * CANVAS_SIZE;
    return y < top + CANVAS_SIZE && y + h > top;
}

void portrait_begin(struct portrait *p, lv_obj_t *widget_obj, lv_color_t *b0, lv_color_t *b1,
                    lv_color_t *b2) {
    lv_color_t *bufs[PORTRAIT_CANVASES] = {b0, b1, b2};
    lv_draw_rect_dsc_t bg;
    init_rect_dsc(&bg, LVGL_BACKGROUND);

    for (int i = 0; i < PORTRAIT_CANVASES; i++) {
        p->canvas[i] = lv_obj_get_child(widget_obj, i);
        p->buf[i] = bufs[i];
        lv_canvas_draw_rect(p->canvas[i], 0, 0, CANVAS_SIZE, CANVAS_SIZE, &bg);
    }
}

void portrait_end(struct portrait *p) {
    for (int i = 0; i < PORTRAIT_CANVASES; i++) {
        rotate_canvas(p->canvas[i], p->buf[i]);
    }
}

void portrait_rect(struct portrait *p, int x, int y, int w, int h, lv_color_t color) {
    lv_draw_rect_dsc_t dsc;
    init_rect_dsc(&dsc, color);

    for (int i = 0; i < PORTRAIT_CANVASES; i++) {
        if (overlaps(i, y, h)) {
            lv_canvas_draw_rect(p->canvas[i], x, y - i * CANVAS_SIZE, w, h, &dsc);
        }
    }
}

void portrait_text(struct portrait *p, int x, int y, int w, int h, const lv_font_t *font,
                   lv_text_align_t align, lv_color_t color, const char *text) {
    if (text == NULL) {
        return;
    }

    lv_draw_label_dsc_t dsc;
    init_label_dsc(&dsc, color, font, align);

    for (int i = 0; i < PORTRAIT_CANVASES; i++) {
        if (overlaps(i, y, h)) {
            lv_canvas_draw_text(p->canvas[i], x, y - i * CANVAS_SIZE, w, &dsc, text);
        }
    }
}

/* Pijltje omhoog (Shift) van 7 x 8 px in achtergrondkleur, voor in een balk. */
static void draw_shift_arrow(struct portrait *p, int x, int y) {
    lv_color_t c = LVGL_BACKGROUND;
    portrait_rect(p, x + 3, y, 1, 1, c);
    portrait_rect(p, x + 2, y + 1, 3, 1, c);
    portrait_rect(p, x + 1, y + 2, 5, 1, c);
    portrait_rect(p, x, y + 3, 7, 1, c);
    portrait_rect(p, x + 2, y + 4, 3, 4, c);
}

void portrait_bar(struct portrait *p, int y, const char *text, lv_text_align_t align, bool shift) {
    portrait_rect(p, 0, y, CANVAS_SIZE, 11, LVGL_FOREGROUND);
    portrait_text(p, 2, y + 2, CANVAS_SIZE - 4, 8, &lv_font_unscii_8, align, LVGL_BACKGROUND,
                  text);
    if (shift) {
        draw_shift_arrow(p, CANVAS_SIZE - 9, y + 2);
    }
}

/* Splits "TOETS actie" bij de eerste spatie. */
static void split_line(const char *line, char *key, size_t key_size, const char **action) {
    const char *space = strchr(line, ' ');
    size_t len = space ? (size_t)(space - line) : strlen(line);
    if (len >= key_size) {
        len = key_size - 1;
    }
    memcpy(key, line, len);
    key[len] = '\0';
    *action = space ? space + 1 : "";
}

static const char *pick_line(const char *line, const char *const *overrides, int max_overrides) {
    if (overrides == NULL) {
        return line;
    }

    char key[KEY_MAX + 1];
    const char *action;
    split_line(line, key, sizeof(key), &action);

    for (int i = 0; i < max_overrides && overrides[i] != NULL; i++) {
        char other[KEY_MAX + 1];
        const char *other_action;
        split_line(overrides[i], other, sizeof(other), &other_action);
        if (strcmp(key, other) == 0) {
            return overrides[i];
        }
    }
    return line;
}

void portrait_key_lines(struct portrait *p, int y, const char *const *lines, int max_lines,
                        const char *const *overrides, int max_overrides) {
    int count = 0;
    while (count < max_lines && lines[count] != NULL) {
        count++;
    }
    if (count == 0) {
        return;
    }

    /* 10 px per regel als het past (vakje 9 hoog), anders 9 px (vakje 8 hoog). */
    int pitch = (y + (count - 1) * 10 + 9 <= PORTRAIT_HEIGHT) ? 10 : 9;
    int box_h = pitch - 1;
    int text_dy = pitch == 10 ? 1 : 0;

    for (int i = 0; i < count; i++) {
        int line_y = y + i * pitch;
        if (line_y + box_h > PORTRAIT_HEIGHT) {
            break;
        }

        char key[KEY_MAX + 1];
        const char *action;
        split_line(pick_line(lines[i], overrides, max_overrides), key, sizeof(key), &action);

        /* Vakje tegen de linkerrand en 2 px tussenruimte: zo passen 4 tekens
         * achter een toets van 4 tekens (WASD Arrw). */
        int box_w = (int)strlen(key) * GLYPH_W + 2;
        portrait_rect(p, 0, line_y, box_w, box_h, LVGL_FOREGROUND);
        portrait_text(p, 1, line_y + text_dy, box_w, 8, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT,
                      LVGL_BACKGROUND, key);

        int action_x = box_w + 2;
        portrait_text(p, action_x, line_y + text_dy, CANVAS_SIZE - action_x, 8,
                      &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT, LVGL_FOREGROUND, action);
    }
}

void portrait_overview(struct portrait *p, int y, const char *const (*items)[2], int count) {
    for (int i = 0; i < count; i++) {
        int item_y = y + i * 23;
        int box_w = (int)strlen(items[i][0]) * GLYPH_W + 2;

        portrait_rect(p, 2, item_y, box_w, 10, LVGL_FOREGROUND);
        portrait_text(p, 3, item_y + 1, box_w, 8, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT,
                      LVGL_BACKGROUND, items[i][0]);
        portrait_text(p, 10, item_y + 12, CANVAS_SIZE - 10, 8, &lv_font_unscii_8,
                      LV_TEXT_ALIGN_LEFT, LVGL_FOREGROUND, items[i][1]);
    }
}

#ifdef CONFIG_SHARP_MIP_ROTATE_180
static const int canvas_pos[PORTRAIT_CANVASES] = {0, 68, 136};
#else
static const int canvas_pos[PORTRAIT_CANVASES] = {92, 24, -44};
#endif

void portrait_create_canvases(lv_obj_t *obj, lv_color_t *b0, lv_color_t *b1, lv_color_t *b2) {
    lv_color_t *bufs[PORTRAIT_CANVASES] = {b0, b1, b2};

    for (int i = 0; i < PORTRAIT_CANVASES; i++) {
        lv_obj_t *canvas = lv_canvas_create(obj);
        lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, canvas_pos[i], 0);
        lv_canvas_set_buffer(canvas, bufs[i], CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);
    }
}
