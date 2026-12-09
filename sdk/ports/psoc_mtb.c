/*
 * ports/psoc_mtb.c — bsp.h implementation for PSoC (PSoC C3, PSoC
 * Edge, PSoC 6) under Infineon ModusToolbox.
 *
 * Fill in the marked spots for your kit — SCB UART instance and LED
 * pin vary per BSP (CYBSP_DEBUG_UART vs a dedicated SCB; keep the
 * protocol UART OFF the KitProg debug UART unless you deliberately
 * share it — see spec §6 on debug/protocol coexistence).
 *
 * Clock: uses the HAL microsecond timer extended to ns. If your tick
 * is 1 kHz SysTick instead, accumulate it — monotonic is all that
 * matters (v0.4 §7.4: MCU uptime, never wall clock).
 */

#include <stdint.h>
#include <string.h>

#include "bsp.h"
#include "protocol.h"

#include "cyhal.h"   /* ModusToolbox HAL */
// #include "cycfg.h" /* device configurator output, if used */

/* Adjust to your design: the SCB block wired to the robotos link. */
static cyhal_uart_t s_uart;
static cyhal_timer_t s_timer;
// #define LINK_LED_PIN   P5_2

void bsp_init(void) {
    const cyhal_uart_cfg_t cfg = {
        .data_bits = 8,
        .stop_bits = 1,
        .parity = CYHAL_UART_PARITY_NONE,
        .rx_buffer = NULL,
        .rx_buffer_size = 0,
    };
    /* Pick pins per your BSP — e.g. P5_0 (RX), P5_1 (TX). */
    cyhal_uart_init(&s_uart, /*TX*/ NC, /*RX*/ NC, NC, NC, NULL, &cfg);
    cyhal_uart_set_baud(&s_uart, 921600, NULL);
    /* No echo: HAL UART never echoes RX. */

    cyhal_timer_init(&s_timer, NC, NULL);
    cyhal_timer_start(&s_timer); /* free-running us counter */

    // cyhal_gpio_init(LINK_LED_PIN, CYHAL_GPIO_DIR_OUTPUT,
    //                 CYHAL_GPIO_DRIVE_STRONG, 0);
}

void bsp_uart_write(const uint8_t *data, size_t len) {
    /* If TX can happen from multiple tasks: guard with a mutex here
     * (spec §3.3). */
    for (size_t i = 0; i < len; i++) {
        cyhal_uart_putc(&s_uart, data[i]);
    }
}

int bsp_uart_read(uint8_t *byte) {
    return cyhal_uart_getc(&s_uart, byte, 0) == CY_RSLT_SUCCESS;
}

uint64_t bsp_mono_ns(void) {
    /* cyhal_timer_read counts at the timer's configured frequency —
     * convert to ns per your timer config (1 MHz assumed here). */
    return (uint64_t)cyhal_timer_read(&s_timer) * 1000ull;
}

void bsp_led_set(int on) {
    // cyhal_gpio_write(LINK_LED_PIN, on ? CYHAL_GPIO_VALUE_HIGH
    //                                   : CYHAL_GPIO_VALUE_LOW);
    (void)on;
}

void bsp_led_rgb(uint8_t r, uint8_t g, uint8_t b) {
    /* TODO: PSoC C3/Edge — WS2812 via SmartIO/SPI MOSI trick, or
     * three TCPWM channels for a common-anode RGB. */
    (void)r; (void)g; (void)b;
}

void bsp_yield(void) {
    /* RTOS build (FreeRTOS via MTB): vTaskDelay(1) or taskYIELD().
     * Bare-metal: empty is fine. */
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

int bsp_battery_mv(void) { return -1; } /* no battery ADC wired */

int bsp_imu_read(float accel_mps2[3], float gyro_rads[3]) {
    (void)accel_mps2; (void)gyro_rads;
    return -1;
}

/* ModusToolbox interrupt lock — cyhal provides critical sections */
uint32_t bsp_buttons(void) { return 0; }
int bsp_pwr_hold(int en) { (void)en; return -1; }
int bsp_rtc_read(bsp_datetime_t *t) { (void)t; return -1; }
int bsp_rtc_set(const bsp_datetime_t *t) { (void)t; return -1; }

void bsp_critical_enter(void) { cyhal_critical_section_enter(); }
void bsp_critical_exit(void) { cyhal_critical_section_exit(); }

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

const char *bsp_hw_model(void) { return "psoc-mtb"; }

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
