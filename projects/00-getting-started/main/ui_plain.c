#include "ui_plain.h"

#include <stdarg.h>
#include <stdio.h>
#include "bsp.h"
#include "ui/display.h"
#include "ui/gfx.h"

#define UI_MAX_LINES 10
#define UI_LINE_H    22
#define UI_TEXT_MAX  39

static display_dev_t *s_disp = NULL;
static rbgfx_t        s_gfx;
static int            s_ready = 0;

int ui_init(void) {
    s_disp = bsp_display();
    if (!s_disp) return -1;

    uint16_t *fb = (uint16_t *)bsp_fb_alloc(
        (size_t)s_disp->res.width * s_disp->res.height * sizeof(uint16_t));
    if (!fb) return -1;

    if (rbgfx_init(&s_gfx, fb, s_disp->res.width, s_disp->res.height, s_disp) != 0) {
        return -1;
    }
    s_ready = 1;
    ui_clear();
    return 0;
}

void ui_clear(void) {
    if (!s_ready) return;
    bsp_display_lock();
    rbgfx_fill(&s_gfx, RBGFX_BLACK);
    rbgfx_flush(&s_gfx);
    bsp_display_unlock();
}

void ui_print(int line, const char *fmt, ...) {
    if (!s_ready || line < 0 || line >= UI_MAX_LINES || !fmt) return;

    char buf[UI_TEXT_MAX];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    int16_t y = (int16_t)(10 + line * UI_LINE_H);
    bsp_display_lock();
    rbgfx_fill_rect(&s_gfx, 0, y, s_disp->res.width, UI_LINE_H, RBGFX_BLACK);
    rbgfx_text(&s_gfx, 8, (int16_t)(y + 3), buf, RBGFX_WHITE, RBGFX_BLACK);
    rbgfx_flush(&s_gfx);
    bsp_display_unlock();
}
