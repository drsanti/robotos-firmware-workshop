/*
 * esp32s3_ble.h — BLE NUS port API (NimBLE on ESP32-S3).
 *
 * The reference BLE transport: registers a GATT service that carries
 * the shared COBS/CRC16 frame protocol over BLE. App-side contract:
 * NimBLE host APIs are single-task (the app task owns them via
 * esp32s3_ble_poll) and GAP/GATT callbacks never block — they set
 * flags, enqueue frames, and queue log lines only.
 */
#ifndef ESP32S3_BLE_H
#define ESP32S3_BLE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Bring up the BLE NUS service and start advertising. Call once from
 * the app task; returns 0 ok. -1 when ble.enabled is off in NVS or
 * NimBLE init fails. */
int esp32s3_ble_start(void);

/* App-task pump — drains the TX notify queue, re-advertises after
 * disconnect, services deferred GAP work, flushes the log queue.
 * Call every app_poll tick. All NimBLE API calls happen here. */
void esp32s3_ble_poll(void);

/* Connected-peer RSSI in dBm, or 0 when no link. Call on the app
 * task (deferred inside poll — never from a GAP callback). */
int esp32s3_ble_rssi(void);

/* Negotiated ATT MTU for the current connection, or 0. */
int esp32s3_ble_mtu(void);

/* Advertised device name ("rb-<mac-suffix>") into `out`. */
void esp32s3_ble_name(char *out, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* ESP32S3_BLE_H */
