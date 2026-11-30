/*
 * Tekenhulp voor het staande scherm (68 x 160), zie draw.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "draw.h"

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

void portrait_bar(struct portrait *p, int y, const char *text, lv_text_align_t align) {
    portrait_rect(p, 0, y, CANVAS_SIZE, 11, LVGL_FOREGROUND);
    portrait_text(p, 2, y + 2, CANVAS_SIZE - 4, 8, &lv_font_unscii_8, align, LVGL_BACKGROUND,
                  text);
}

void portrait_lines(struct portrait *p, int y, const char *const *lines, int max_lines) {
    for (int i = 0; i < max_lines && lines[i] != NULL; i++) {
        int line_y = y + i * LINE_PITCH;
        if (line_y + 8 > PORTRAIT_HEIGHT) {
            break;
        }
        portrait_text(p, 2, line_y, CANVAS_SIZE - 2, 8, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT,
                      LVGL_FOREGROUND, lines[i]);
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
