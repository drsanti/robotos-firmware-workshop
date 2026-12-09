/*
 * ports/bare_metal.c — template bsp.h implementation for bare-metal
 * / vendor-HAL targets (NXP MCUXpresso, Microchip MPLAB Harmony/MCC,
 * STM32 HAL, Zephyr, etc.).
 *
 * Fill in the five functions with your UART + timer primitives. The
 * protocol layer doesn't care what's underneath — it only needs bytes
 * in, bytes out, and a monotonic clock.
 */

#include <stdint.h>

#include "bsp.h"
#include "protocol.h"

/* Bring in your vendor headers here, e.g.:
 *   #include "fsl_lpuart.h"      // NXP
 *   #include "plib_uart1.h"     // Microchip Harmony
 *   #include "stm32xx_hal.h"    // ST
 */

/* Critical section — bare-metal interrupt mask. On a superloop-only
 * build (no ISRs producing frames) these can be empty. */
#if defined(__arm__) || defined(__thumb__)
static unsigned s_irq_state;
#endif
void bsp_critical_enter(void) {
    __asm volatile("" ::: "memory");
#if defined(__arm__) || defined(__thumb__)
    __asm volatile("mrs %0, primask\ncpsid i" : "=r"(s_irq_state));
#else
    __asm volatile("" ::: "memory");
#endif
}
void bsp_critical_exit(void) {
#if defined(__arm__) || defined(__thumb__)
    __asm volatile("msr primask, %0" :: "r"(s_irq_state));
#endif
    __asm volatile("" ::: "memory");
}

void bsp_init(void) {
    /* TODO: init clocks, UART (8N1, your baud), LED GPIO. Ensure the
     * UART does NOT echo RX (spec §3.4). */
}

void bsp_uart_write(const uint8_t *data, size_t len) {
    /* TODO: blocking TX. If this can be called from >1 context, wrap
     * in a mutex/critical section (spec §3.3). */
    (void)data;
    (void)len;
}

int bsp_uart_read(uint8_t *byte) {
    /* TODO: non-blocking single-byte read; return 0 when empty. */
    (void)byte;
    return 0;
}

uint64_t bsp_mono_ns(void) {
    /* TODO: monotonic counter -> ns. A 1 MHz hardware timer, SysTick
     * accumulation, or RTOS tick are all fine — it only needs to be
     * monotonic. */
    return 0;
}

void bsp_led_set(int on) {
    /* TODO: your actuator GPIO. Keep it non-blocking. */
    (void)on;
}

void bsp_led_rgb(uint8_t r, uint8_t g, uint8_t b) {
    /* TODO: WS2812 bit-bang / SPI-DMA / PWM triple. On a monochrome
     * board, mapping onto bsp_led_set(b on/off) is fine too. */
    (void)r; (void)g; (void)b;
}

void bsp_yield(void) {
    /* bare-metal superloop: nothing needed. On an RTOS port this is
     * where taskYIELD()/vTaskDelay(1) goes (spec §7.4 — comms must
     * not starve the idle task). */
}

struct display_dev *bsp_display(void) {
    return 0; /* no panel on this port */
}

void *bsp_fb_alloc(size_t bytes) {
    (void)bytes;
    return 0;
}
void bsp_fb_free(void *p) {
    (void)p;
}
void bsp_display_lock(void) {}
void bsp_display_unlock(void) {}

int bsp_audio_init(void) { return -1; }
size_t bsp_audio_write(const int16_t *pcm, size_t frames) {
    (void)pcm; (void)frames; return 0;
}
void bsp_audio_volume(uint8_t percent) { (void)percent; }
int    bsp_mic_enable(int on) { (void)on; return -1; }
size_t bsp_audio_read(int16_t *pcm, size_t frames) {
    (void)pcm; (void)frames; return 0;
}
void   bsp_mic_gain(uint8_t percent) { (void)percent; }
void   bsp_mic_mute(int on) { (void)on; }

int bsp_battery_mv(void) { return -1; }

int bsp_imu_read(float accel_mps2[3], float gyro_rads[3]) {
    (void)accel_mps2; (void)gyro_rads;
    return -1;
}

uint32_t bsp_buttons(void) { return 0; }
int bsp_pwr_hold(int en) { (void)en; return -1; }
int bsp_rtc_read(bsp_datetime_t *t) { (void)t; return -1; }
int bsp_rtc_set(const bsp_datetime_t *t) { (void)t; return -1; } /* no battery ADC wired */

int  bsp_wifi_load_creds(char *s, size_t sn, char *p, size_t pn,
                           char *c, size_t cn) {
    (void)s; (void)sn; (void)p; (void)pn; (void)c; (void)cn; return -1;
}
int  bsp_wifi_save_creds(const char *s, const char *p, const char *c) {
    (void)s; (void)p; (void)c; return -1;
}
int  bsp_wifi_connect(const char *s, const char *p) {
    (void)s; (void)p; return -1;
}
int  bsp_wifi_ready(void) { return 0; }
int  bsp_wifi_last_reason(void) { return 0; }
int  bsp_wifi_last_rc(void) { return -1; }
int  bsp_wifi_scan_ssid(const char *s) { (void)s; return -1; }
int  bsp_wifi_disconnect(void) { return 0; }
int  bsp_wifi_pause_for_ble(int pause) { (void)pause; return 0; }
int  bsp_wifi_paused_for_ble(void) { return 0; }
int  bsp_wifi_ip(char *b, size_t n) { (void)b; (void)n; return -1; }
int  bsp_wifi_rssi(void) { return 0; }
int  bsp_wifi_set_enabled(int en) { (void)en; return -1; }
int  bsp_wifi_enabled(void) { return 0; }
unsigned long bsp_free_heap(void) { return 0; }

/* no unique hw id exposed yet — callers fall back to a name */
uint32_t bsp_caps(void) { return 0u; }

const char *bsp_hw_model(void) { return "bare-metal"; }

int bsp_identity(char *buf, size_t n) { (void)buf; (void)n; return -1; }
int bsp_mac_str(char *buf, size_t n) { (void)buf; (void)n; return -1; }
int bsp_param_get(const char *n, char *b, size_t bn) {
    (void)n; (void)b; (void)bn; return -1;
}
int bsp_param_set(const char *n, const char *v) {
    (void)n; (void)v; return -1;
}
void bsp_reboot(void) { /* stub — template port has no reset API */ }

int bsp_touch_read(bsp_touch_sample_t *s) { (void)s; return -1; }
