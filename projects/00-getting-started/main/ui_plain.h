#ifndef UI_PLAIN_H
#define UI_PLAIN_H

/**
 * Plain text console helper for 320x240 LCD (10 lines: 0..9).
 * Keeps all framebuffer and graphics code out of main.c.
 */
int  ui_init(void);
void ui_clear(void);
void ui_print(int line, const char *fmt, ...);

#endif /* UI_PLAIN_H */
