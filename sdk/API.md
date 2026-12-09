# robotos firmware library — API reference

`librobotos_fw.a` — portable C99 **robotos** middleware for MCUs
(ROS 2–like mental model; not ROS itself): COBS+CRC16 wire protocol
over serial (and BLE), protobuf payloads, an optional zenoh-pico mesh
peer, and reusable Feature modules (`rb_param_*`, `rb_mod_*`, DSP, …).
The library is **freestanding C99 — no RTOS or ESP-IDF dependency**;
all board contact goes through two seams you implement:

- **`bsp.h`** — the HAL (UART, clock, critical section, wifi, mic…)
- **`middleware/zpeer.h`** — the zenoh session driver, **only** when
  you use `zlink`/zenoh uplinks. Serial-only consumers compile
  `ports/zpeer_null.c` (all calls fail-safe) and get `uplink` +
  `rb_cmd_*` for free.

ESP-IDF integration: `apps/robotos_board/components/robotos_fw` builds
`librobotos_fw.a`; `main/` holds the reference app (`app.c` — HAL
wiring, topic table, UI pages).

## Layers

```
your app.c                       HAL wiring, topic table, handlers
─────────────────────────────────────────────────────────────────
rb.h / rb_serial.h               node, pub, sub, log, heartbeat, COBS
protocol.h                       wire msg types (shared with host)
serial_proto/ robotos_proto/     nanopb codec (sp_encode/sp_decode)
middleware/rb_mod.h              module table + 1 ms tick executor
middleware/uplink.h              multi-transport pub (serial|zenoh|BLE)
middleware/rb_param.h            ParamCmd table + NVS restore
middleware/rb_cmd.h              reboot / timesync / route handlers
middleware/fx/fx.h               LED segment engine + SFX queue
middleware/wave.h maprange.h     waveforms, range mapping
middleware/touch.h              capacitive-touch events -> wire
middleware/rb_key.h              physical buttons: debounce +
                                SHORT/LONG/DOUBLE -> wire 0x2c
middleware/sound/                DSP chain: vco, adsr, biquad, seq,
                                 softclip, delay, mic
middleware/zlink.h               creds→wifi→zpeer bring-up, zpub/zsub
                                 tables, cmd queue, presence token
middleware/ble_nus.h             BLE as a third wire transport —
                                 same COBS frames over a GATT rx/tx
─────────────────────────────────────────────────────────────────
ports/bsp.h                    HAL seam #1 — you implement
middleware/zpeer.h               HAL seam #2 — zenoh only (or
                                 compile ports/zpeer_null.c)
```

## Public naming map

**`rb` = robotos.** Prose says *robotos*; C symbols use `rb_*`.
Full standard: [`docs/NAMING.md`](docs/NAMING.md). Students:
workshop `NAMING.md` (five layers).

| Layer | Prefix | Belongs to |
|---|---|---|
| Runtime | `rb_*`, `RB_*` | core node/pub/sub, status codes, pool sizes |
| Wire | `rsp_*`, `RSP_*` | wire codec + msg-type constants (`protocol.h`) |
| Features | `rb_mod_*`, `rb_module_t` | registry + 1 ms executor (`rb_mod.h`) |
| Features | `rb_param_*` | wire parameter table (`rb_param.h`) |
| Features | `rb_cmd_*` | stock board-management cmds (`rb_cmd.h`) |
| Features | `rb_key_*`, `RB_KEY_*` | button press classifier 0x2c (`rb_key.h`) |
| Features | `rb_uplink_*`, `RB_UPLINK_*` | multi-transport pub (`rb_uplink.h`) |
| Features | `rb_touch_*`, `RB_TOUCH_EV_*` | touch events (`rb_touch.h`) |
| Features | `rb_fx_*`, `rb_fx_sfx_*`, `RB_FX_*` | LED + SFX queue (`rb_fx.h`) |
| Features | `rb_wave_*`, `rb_map_*` | waveform + range map |
| Features | `rb_sfx_*`, `rb_mic_*`, `RB_SFX_*` | sound DSP + mic |
| Features | `rb_ble_*` | BLE GATT transport (`rb_ble.h`) |
| Features | `rb_zlink_*` | zenoh link bring-up (`rb_zlink.h`) |
| Port seam | `zpeer_*`, `ZPEER_*` | zenoh session driver (not student API) |
| Codec | `sp_*` | serial_proto helpers |
| Features | `rb_ui_*`, `rb_draw_*`, `rb_rtc_*` | UI cmds / draw ops / wall clock |
| UI | `disp_*`, `display_dev_t` | display driver type |
| Board | `bsp_*` | **yours to implement** — the HAL |
| Port-private | `esp32s3_*` | reference board port (`ports/`) |

**Phase B:** new modules must ship as `rb_<domain>_` only. Old bare
prefixes are gone — do not reintroduce them.

## Shipped header set (binary distribution)

`librobotos_fw.a` ships with this tree preserved — relative includes
(`"../rb.h"`, `"../../serial_proto/serial.pb.h"`) pin the layout.
Put `firmware-esp32-s3-dev/` on `-I` and the headers resolve:

```
firmware-esp32-s3-dev/
  rb.h  rb_serial.h  rb_version.h  bsp.h  protocol.h
  middleware/*.h  middleware/fx/fx.h  middleware/sound/*.h
  ui/{ui.h,gfx.h,display.h,font8x16.h}
  serial_proto/{serial.pb.h,serial_proto.h}
  robotos_proto/{envelope.pb.h,imu.pb.h}
  vendor/nanopb/{pb.h,pb_common.h,pb_encode.h,pb_decode.h}
```

Generated headers use `#include <pb.h>` — the consumer's build must
add `-Ivendor/nanopb -Iserial_proto -Irobotos_proto`. The archive
already contains the nanopb runtime (**0.4.9.1**, default
`pb.h` config — `pb_msgdesc_t` layout is config-sensitive): **do not
link a second nanopb** — use the shipped `pb.h` for your own
generated messages. Consumers needing a different nanopb build must
rebuild the library from source.

Return convention: **all errors are negative** (`-errno` style);
`rb_status_t` (`rb.h`) follows the same rule — `if (rc < 0)` works
everywhere. `0`/positive = success.

## Bring-up sequence (the init contract)

The full ordering lives in `app.c:app_init` — canonical order:

```c
bsp_init();                     /* HAL first                    */
rb_transport_serial_init(&link);  /* COBS UART transport          */
rb_node_init(&node, &cfg);        /* cfg.transport = &link.base   */
rb_cmd_bind_log(&node);           /* optional: framed log output  */
rb_cmd_reboot_hook(zpeer_close);  /* optional: clean presence drop*/
rb_uplink_init(RB_UPLINK_ROUTE_SERIAL | RB_UPLINK_ROUTE_ZENOH);
rb_param_init(PARAMS, N, emit_fn, NULL);
rb_zlink_init(&zlink_cfg);           /* references rb_uplink_t* — bind   */
/* rb_uplink_bind(&u_x, &pub, schema) + rb_uplink_zpub BEFORE bring_up    */
rb_pub_init / rb_sub_init ×N;
rb_param_restore();               /* apply NVS-persisted params   */
rb_mod_register(...) per module;  /* executor-bound units         */
rb_ble_init(&node); rb_ble_set_tx(notify_fn, user);  /* BLE opt. */
rb_mic_init / bsp_audio_init / …;  /* feature blocks               */
rb_zlink_bring_up();                 /* wifi+zenoh — AFTER bindings  */
```

## Runtime task contract

Two contexts, strictly separated:

```c
/* app task — the only place wire I/O drains. Call every loop tick */
rb_spin_once(&node);      /* serial rx dispatch + TXQ drain       */
rb_zlink_poll();             /* zenoh cmd-queue drain (cheap if down)*/
rb_ble_poll();           /* BLE notify drain + GAP-deferred work  */
esp32s3_ble_poll();       /* port-side NimBLE pump (ESP32-S3 ref)  */
rb_cmd_poll();            /* fires deferred reboot                */
bsp_yield();            /* RTOS: vTaskDelay(1); bare: empty      */

/* executor task — 1 ms tick, never from ISR */
void tick(void *_) { rb_mod_executor_tick(millis()); }
```

`rb_mod_executor_tick` runs registered `rb_module_t`s (wave, fx_led,
mic…) — they must never block. Everything a wire handler can't do
quickly gets deferred to the app task (`rb_ble_feed` → queue,
`zpeer_sub_cb` → queue, `WifiCtl` → deferred bring-up).

Stack budgets (a caller's task must clear these):

| Path | Stack | Runs on |
|---|---|---|
| `rsp_frame_encode` | ~1 KB (`wire[RSP_WIRE_MAX]`) | app task (poll drain) |
| `rb_ble_feed` | ~1 KB static buf + ~1 KB decoder | your BLE host task |
| `zcmd_cb` (zpeer sub) | ~1.2 KB `Envelope` decode | zenoh-pico rx task |

Rule of thumb: **≥ 2 KB stack headroom** on any task that touches a
feed/poll path; the reference app uses 8 KB for main (`sdkconfig`).

## Core — rb.h / rb_serial.h

```c
rb_transport_serial_init(&link);                       // COBS UART
rb_node_init(&node, &(rb_node_cfg_t){ .transport = &link.base,
              .name = "my_robot", .heartbeat_ms = 1000 });
rb_pub_init(&node, &pub, RSP_MSG_IMU);                 // telemetry
rb_sub_init(&node, &sub, RSP_MSG_CMD_BASE, on_cmd, NULL);
rb_publish(&pub, buf, len);      rb_log(&node, "fmt", ...);
rb_send(&node, msg_type, buf, len);   // raw framed send
rb_spin_once(&node);                 // poll_rx + dispatch + TX drain
const char *rb_fw_version(void);     // "robotos-fw/x.y.z"
```

`rb_sub_cb` runs synchronously inside `rb_spin_once`'s dispatch (app
task); return `0` or a negative error → CmdAck rc. Node diag
counters on `rb_node_t` (`n_rx_frames`, `n_rx_unknown`,
`n_tx_frames`, `n_tx_failed`), transport counters on
`rb_serial_transport_t` (`n_rx_rejected`, `n_rx_junk`). The
`node.cmd_ack` hook fires after every ack — it carries `req_seq` so
the app can correlate (sub cbs don't see it).

`rb_serial` pool knobs `RB_MAX_PUBS`/`RB_MAX_SUBS` (default **16**)
size `rb_node_t`'s arrays — **frozen for binary consumers**: they
must match the archive's build; retuning requires a source rebuild.

## uplink — publish on serial AND zenoh AND BLE

```c
static rb_uplink_t u_imu;
rb_uplink_init(RB_UPLINK_ROUTE_SERIAL | RB_UPLINK_ROUTE_ZENOH);      /* singleton */
rb_uplink_bind(&u_imu, &imu_pub, "robotos.sensor.v1.ImuSample");
rb_uplink_zpub(&u_imu, zpeer_pub_declare("robotos/0/topic/.../imu"));
rb_uplink_ble(&u_imu, 1);                        /* opt into RB_UPLINK_ROUTE_BLE */
rb_uplink_pub(&u_imu, buf, len);                 // → routes that are up
rb_uplink_route();            rb_uplink_set_route(mask);   // runtime mask
```

Route bits: `RB_UPLINK_ROUTE_SERIAL 0x01` `RB_UPLINK_ROUTE_ZENOH 0x02` `RB_UPLINK_ROUTE_BLE 0x04`.
BLE frames cap at ~250 B effective (ATT MTU 256 → ~253 B notifies;
`BLE_TXQ_MAX` accepts 368 B but the radio drops larger) — keep big
streams (`MicPcm` ~725 B) off `RB_UPLINK_ROUTE_BLE`.

## rb_param — table-driven wire params

```c
static rb_param_t PARAMS[] = {
    {"mic.gain", "i64", "micgain", 1, gain_get, gain_set, 0}, // nvs+persist
    {"mic.enabled", "bool", NULL, 0, en_get, en_set, 0},
};
rb_param_init(PARAMS, N, emit_fn, NULL);   /* singleton */
rb_param_restore();                        // apply persisted values
rb_sub_init(&node, &sub, RSP_MSG_CMD_PARAM, rb_param_on_cmd, NULL);
```

Ops (`0x8a` `ParamCmd`): `0` get, `1` set runtime, `2` list, `3`
set+persist. rc: `0` ok, `-2` not found, `-22` bad value/kind,
`-30` read-only. `.nvs` names the NVS key (≤15 chars); `.persist`
means `rb_param_restore` applies it at boot. `rb_param_get_fn`/
`rb_param_set_fn` run on the app task inside dispatch — they may
block on NVS briefly but must not be long-running.
`rb_param_event_fn` emit hook → `ParamEvent` uplink.

## rb_cmd — stock board-management handlers

```c
rb_sub_init(&node, &s1, RSP_MSG_CMD_REBOOT, rb_cmd_reboot, NULL);
rb_sub_init(&node, &s2, RSP_MSG_CMD_TIME,   rb_cmd_timesync, NULL);
rb_sub_init(&node, &s3, RSP_MSG_CMD_ROUTE,  rb_cmd_route, NULL);
rb_cmd_bind_log(&node);              /* rb_log → wire frame       */
rb_cmd_reboot_hook(zpeer_close, NULL);
rb_cmd_poll();                       /* every app tick            */
int64_t rb_cmd_unix_ns(void);        /* synced wall clock, -1     */
int rb_cmd_time_synced(void);
```

`rb_cmd_route` needs `rb_uplink_init` first (it writes the route mask).

## fx — LED segment patterns + SFX queue

```c
rb_fx_led_init(&(rb_fx_led_ctx_t){ .out = my_led_out,
            .manual_until_ms = &hold_ms });
rb_mod_register(&rb_fx_led_module);             // 1 ms pattern engine
rb_fx_led_apply(pat, RB_FX_LED_BLINK);         // [delay][on][off][end] × n
rb_fx_led_solid(r, g, b);    rb_fx_led_stop();
rb_fx_sfx_request(3, vol, loops, dur_s);    // queue a sound request
rb_fx_sfx_take(&preset, &vol, &loops, &dur);// consumer side (sfx task)
rb_fx_sfx_prog_load(pb_decoded);            // upload a user program
rb_fx_sfx_user(&n);                          // uploaded steps, or NULL
```

`rb_fx_led_out_t` runs on the **executor's 1 ms task** — keep it cheap
(write GPIO/PWM registers, never block). Channel state is updated
under `bsp_critical_*` — cross-task callers are safe.
`RB_FX_SFX_USER_STEPS_MAX` (64) caps uploaded programs.

## touch — multi-point input events

```c
rb_touch_t t;
rb_touch_init(&t, &(rb_touch_cfg_t){
    .deadband_px = 2,           /* MOVE threshold (0 -> default 2) */
    .rate_cap_hz = 60,          /* per-point MOVE cap (0 -> 60)    */
    .local_sink = my_ui_feed,   /* raw contact set, local consumer */
    .uplink = &u_touch });      /* wire publish — NULL = local only */

rb_touch_module_bind(&mod, &t, 10);    /* executor glue, 10 ms poll */
rb_mod_register(&mod);
/* or hand-roll: bsp_touch_read(&s); rb_touch_feed(&t, &s, now_ms); */
```

Wire semantics: `TouchEvent.points[]` carries only CHANGED contacts
(UP entries ride with the last position — keep an id→state map).
Port contract: `bsp_touch_read` returns a `bsp_touch_sample_t`
(n contacts, raw event flags, normalized gesture) — chip decode
stays port-side. `touch.o` pulls `uplink.o` → the `zpeer_*` seam
applies even when `cfg.uplink` is NULL (use `ports/zpeer_null.c`).

## rb_mod — registry / executor (module plumbing)

```c
rb_module_t m = { .name="sfx", .ctx=&s, .init=.., .execute=..,
                  .deinit=.., .period_ms=1 };
rb_mod_register(&m); rb_mod_unregister(&m); rb_mod_find("sfx");
rb_mod_executor_tick(now_ms);          // call every 1 ms on the tick task
rb_mod_executor_runs()  rb_mod_executor_errors()   // counters
rb_mod_count()  rb_mod_at(i)           // table iteration (tools)
```

`rb_mod_exec_fn` runs on the tick task, must never block. The tick
task is app-supplied (1 ms `vTaskDelayUntil` loop on FreeRTOS — see
`main.c`). `g_rb_mod_tick_miss` counts late ticks.
`RB_MOD_MAX_MODULES` (8) and `RB_MOD_MAX_ERRORS` (8) are
`#ifndef`-overridable **at source-build time only**.

## wave / maprange — generators & mapping

```c
rb_wave_init(&w, &(rb_wave_cfg_t){ .freq_hz=440, .amplitude=0.5, ...});
rb_wave_execute(&w);              /* 1 ms step; rb_wave_execute_dt() custom */
rb_wave_set_freq / _amplitude / _offset / _shape / _duty / _phase
rb_wave_start / rb_wave_stop / rb_wave_burst(&w, cycles)
rb_wave_module_bind(&mod, &w, "vco", 1);   /* executor-bound wrapper    */

rb_map_init(&mr, &(rb_map_cfg_t){in_min,in_max,out_min,out_max});
rb_map_apply(&mr, x);   rb_map_mod   /* executor wrapper */
```

Shapes: `WAVE_SHAPE_{SIN,SQUARE,TRIANGLE,SAWTOOTH}`; `rb_wave_t` is
instance-clean (multi-instance OK). `sink`/`sink_user` hook each
sample into a `rb_mod_sink_t` chain.

## sound/* — DSP chain (16 kHz mono, `RB_SFX_FS`)

```c
rb_sfx_vco_init(&vco, &cfg);  rb_sfx_vco_set_freq(&vco, hz);
rb_sfx_biquad_init(&bq);  rb_sfx_biquad_set_lpf/hpf(&bq, fc, q);
rb_sfx_adsr_init(&e, &cfg);  rb_sfx_adsr_gate(&e, on);  rb_sfx_adsr_active(&e);
rb_sfx_softclip_init(&c, drive);
rb_sfx_delay_init(&d, buf, 250, 0.4, 0.3);
rb_sfx_seq_init(&seq, &cfg);  rb_sfx_seq_start/stop/running/tick;

rb_mic_init(&mic, chain, n, level_cb, level_user, pcm_cb, pcm_user);
rb_mic_apply_cmd(&mic, &cmd);       /* MicCmd → apply + ParamEvent     */
rb_mic_module_bind(&mod, &mic);     /* executor-bound audio pump       */
```

`mic` pulls `bsp_audio_read` frames (4 ms, must not block), runs
the stage chain, and emits `AudioLevel`/`MicPcm` via the bound
uplinks. `rb_mic_apply_cmd` takes the generated `MicCmd` type.

## ble_nus — BLE as a third transport

```c
rb_ble_init(&node);
rb_ble_set_tx(notify_fn, user);   // port: GATT notify writer
rb_ble_feed(buf, n);              // port: GATT write → decoder
rb_ble_poll();                    // app tick — drains cmd+tx queues
rb_ble_connected();  rb_ble_set_connected(on);  rb_ble_logf(...)
rb_ble_dropped()  rb_ble_rx_bytes()  rb_ble_tx_bytes()
```

`rb_ble_feed` runs on the BLE host task — it decodes into the shared
`rb_on_frame` queue only; never blocks, never calls NimBLE.
`rb_ble_tx_t` runs inside `rb_ble_poll` on the app task (the only
task that may call `ble_gatts_notify_custom`).
`rb_ble_set_connected` is safe from any context (volatile store).
Port side (`ports/esp32s3_ble.c` + `ports/esp32s3_ble.h`, NimBLE):
service `726f626f-746f-5300-8000-000000000001`, rx `...02` (write →
feed), tx `...03` (notify ← queued writes).

## zlink — board-side zenoh bring-up (the easy path)

```c
static const rb_zlink_pub_t ZPUBS[] = {
    {"robotos/0/topic/robot/01/sensor/imu", &u_imu}, ...};
static const rb_zlink_sub_t ZSUBS[] = {
    {"robotos/0/topic/robot/01/actuator/led/cmd", RSP_MSG_CMD_BASE}, ...};
rb_zlink_init(&(rb_zlink_cfg_t){ .node = &node, .pubs = ZPUBS,
    .n_pubs = N, .subs = ZSUBS, .n_subs = M,
    .presence_ke = "robotos/0/presence/<uuid>",
    .settle_ms = rtos_delay });        /* singleton */
rb_zlink_bring_up();   // creds→wifi→zpeer→declares→presence token
rb_zlink_poll();       // every app tick — drains zenoh cmd queue
rb_zlink_down();       // session close + clear zpubs
rb_zlink_up()  rb_zlink_wifi_configured()
rb_zlink_zcmd_rx()  rb_zlink_zcmd_dropped()
```

Requires `rb_uplink_init` first (`rb_zlink_cfg_t.pubs` references
`rb_uplink_t*`) and bound zpubs before `rb_zlink_bring_up`. zenoh cmds are
Envelope-decoded on the pico read task, queued, and dispatched
through `rb_on_frame` on the app task — identical to the serial wire
path (CmdAcks included).

## zpeer — HAL seam #2 (zenoh session driver)

**Not in the archive** — implement against zenoh-pico (reference:
`ports/zpeer_espidf.c`) or compile `ports/zpeer_null.c` for
zenoh-less builds. `zlink` + `uplink` reference these seven:
`zpeer_open` `zpeer_close` `zpeer_poll` `zpeer_pub_declare`
`zpeer_put_msg` `zpeer_sub_declare` `zpeer_presence_declare`. Full
surface in `middleware/zpeer.h` (also `zpeer_put`, `zpeer_ready`,
`zpeer_read_task_running`, `zpeer_puts/put_fails/keepalives`).

`zpeer_sub_cb_t` fires on zenoh-pico's read task — enqueue only,
never block. `zpeer_poll` drains the queued puts on the app task.

## HAL contract — `bsp.h` (you implement)

**Required set depends on which lib modules you pull** (archive
members link on demand):

| Modules used | `bsp_*` you must implement |
|---|---|
| `rb` + `rb_serial` (serial only) | `bsp_uart_write` `bsp_uart_read` `bsp_mono_ns` `bsp_critical_enter` `bsp_critical_exit` (+`bsp_yield` on RTOS) |
| + `stdcmd` | + `bsp_reboot` |
| + `params` | + `bsp_param_get` `bsp_param_set` (NVS seam) |
| + `uplink`/`zlink` | + `zpeer_*` (seam #2 — or `ports/zpeer_null.c`) and the whole `bsp_wifi_*` group for `zlink` |
| + `sound/mic` | + `bsp_mic_enable` `bsp_mic_gain` `bsp_mic_mute` `bsp_audio_read` |
| app-side only (the lib never calls these) | `bsp_init` `bsp_led_*` `bsp_display` `bsp_touch_read` `bsp_battery_mv` `bsp_audio_init/write/volume` `bsp_imu_read` `bsp_identity` `bsp_mac_str` `bsp_hw_model` `bsp_caps` `bsp_free_heap` `bsp_wifi_ip/rssi/disconnect/save_creds/set_enabled` |
| + `rtc` (stdcmd TimeSync persists) | `bsp_rtc_read` `bsp_rtc_set` — -1 on boards without a battery RTC |
| + `key` | `bsp_buttons` (pressed bitmask; 0 = none/absent) — `bsp_pwr_hold` optional latch |

Semantics per function are documented inline in `bsp.h` — units
(mV, ns, dBm), NULL/-1 semantics, NVS key limits. Notes:

- `bsp_uart_write` — blocking or drop-and-short-write; frames are
  small and queued; a short write returns less than `len` (counted as
  a drop). Never inject raw text mid-frame on the protocol UART.
- `bsp_critical_enter/exit` — task context only (never ISR on
  ESP-IDF); a plain interrupt mask is enough on bare metal; empty on
  a strict single-context superloop.
- `bsp_audio_read` — called on the 1 ms executor tick: must return
  available samples without blocking (≤ a few ms).
- `bsp_audio_write` — expected to block for pacing.
- `bsp_wifi_connect` — may block ~10 s; only ever called on the app
  task via `rb_zlink_bring_up`.
- `bsp_display` returns `struct display_dev*` — type lives in
  `ui/display.h`; return NULL for headless ports.
- `bsp_fb_alloc` / `bsp_fb_free` — large RGB565 framebuffer (prefer
  PSRAM). Required by `rb_term` and the status UI; return NULL when
  unsupported.
- `rb_display_*` / `rb_screen_*` / `rb_layout_*` (`rb_screen.h`) +
  leaf widgets — LCD UI tree:
  `display` (FB) → `screen` (root) → `layout` (rows/cols/grid) →
  leaves. `rb_screen_reflow` sizes children. Draws take
  `bsp_display_lock` (recursive mutex on ESP).
  - `rb_style_*` (`rb_style.h`) — shared roles (`PRIMARY`…
    `LIGHT`). Every leaf has `rb_*_set_style` (preset) **and**
    fine RGB/geometry setters that override after the preset.
  - `rb_label_*` — `set_style` / `set_color` / `set_fg_rgb` /
    `set_bg_rgb` / align / scale / padding.
  - `rb_led_*` — `set_style` / `set_rgb` / `set_frame_rgb` /
    `set_body_rgb` / `set_intensity` / shape.
  - `rb_switch_*` — `set_style` / `set_on_rgb` / `set_off_rgb` /
    `set_knob_rgb` / labels / shape; `set_on_change` (user toggle
    only; outside display lock); `feed_touch`.
  - `rb_button_*` — `set_style` / face·text·border RGB / border
    show·width / indicator size·rgb; `set_on_event` with
    `DOWN` / `UP` / `CLICK` (lift over button; toggle flips on
    `CLICK`; outside lock); `feed_touch`.
  - `rb_slider_*` — `set_label` / `set_show_value` /
    `set_show_fill` (default off = dark track); `set_style`
    (colored thumb); track·fill·thumb·text RGB / thumb radius /
    track thickness / thumb border; H/V layout (V: value above,
    label below; H: label+value row above rail); INPUT/PROGRESS;
    `set_on_change` (drag value change; not `set_value`);
    `feed_touch`.
  - `rb_checkbox_*` — `set_style` / box·fill·mark·text RGB /
    `set_label` / `set_on` / `set_on_change` (user toggle;
    outside lock); `feed_touch`.
  - `rb_radio_*` / `rb_radio_group_*` — circle + dot; exclusive
    group (`group_add` / `group_select` / `group_set_on_change`);
    ring·fill·dot·text RGB / `set_label` / `set_style`;
    `feed_touch` selects (does not toggle off); outside lock.
  - `rb_gauge_*` — horseshoe (270° CW from bottom-left; 50% at top).
    Snap defaults: track `#45474a`, fill `#42f5ad`, cell `#1a1c23`.
    Center stack: `set_unit` / value / `set_label`. Modes:
    `DISPLAY` (default) / `INPUT` (`feed_touch` + `set_on_change`).
    `set_bands(warn, danger)` switches fill to warn/danger RGB when
    value crosses thresholds (`> max` disables). Also `set_range` /
    `set_value` / `set_style` / track·fill·warn·danger·text RGB /
    `set_show_value` / `set_thickness` / `set_sweep_deg` /
    `set_start_deg`. Uses `rbgfx_fill_arc` (signed sweep).
  - `rb_progress_*` — DISPLAY-only bar (H/V). H: label|value above
    round-rect rail, fill L→R; V: value above / label below, fill
    bottom→top. Corners via `rbgfx_fill_round_rect` (modest radius,
    not capsule ends). `set_bands(warn, danger)` same as gauge. Also
    `set_orient` / `set_range` / `set_value` / `set_style` /
    `set_label` / `set_show_value` / `set_track_thickness` /
    track·fill·warn·danger·text RGB. No thumb / no touch in v1
    (slider remains the interactive control).
  - `rb_vu_*` — DISPLAY segmented VU / bargraph (multi-instance like
    gauge: caller owns `rb_vu_t` structs, no globals). Row/column of
    colored boxes with peak-hold tick. Not mic-only — any scalar
    (audio, CPU %, battery, RSSI, …). Scales: `LINEAR` (`set_range` +
    `set_value` / `set_peak`) or `DBFS` (`set_level(rms, peak)` amp
    0..32767 → `floor_db`..0). Appearance: `set_segments` /
    `set_zones(warn, danger)` / gap·thickness·radius / hold·decay ms /
    ok·warn·danger·track·peak·text RGB / `set_style` / label /
    `show_value` / `show_peak` / `set_clipped`. Call `rb_vu_tick` when
    idle so peak-hold decays. No touch.
  - `rb_barchart_*` — DISPLAY N-bar chart (multi-instance). FFT bins,
    histograms, EQ, category scores — not a time strip (`rb_chart`)
    and not a single-level meter (`rb_vu`). Orient: `VERTICAL`
    (default; bars grow bottom→top) or `HORIZONTAL` (left→right).
    `set_bins` (1..64) / `set_range` / `set_autoscale` /
    `set_values`·`set_value` / gap·radius·pad / title / baseline /
    optional bin labels / height `set_bands` / shared or per-bin RGB /
    `set_style`. No touch / no stacked groups in v1.
  - `rb_chart_*` — multi-instance multi-channel scope (like term panes).
    Up to 6 float channels (IMU-friendly). Modes via `set_mode`:
    `SCROLL` (strip column advance, tiny RAM) or `HISTORY` (caller
    ring via `set_history(buf, cap)` + full redraw). Per pane:
    `set_channels` / `set_channel_label` / `set_channel_rgb|style` /
    shared or per-ch `set_range` / `set_autoscale` / title·legend·
    grid·zero / `set_paused` / `push`·`push_frame`·`push_vec3` /
    `clear`. No touch in v1.
  - `rb_level_*` — DISPLAY spirit-level bubble. `set_accel_mps2` /
    `set_accel_g` moves the ball from ax/ay (clamped ±1 g); radius
    follows the layout cell. `set_live` paints a white core when the
    sensor is ok. Crosshair / ring / ball RGB. No touch.
  - `rb_imu_readout_*` — DISPLAY companion for IMU dashboards:
    bipolar accel bars (±`acc_span`, default ±2 g) + gyro text +
    live/fail status. `set(acc, gyro, live)`; optional
    `set_status("IMU sim")` overrides the footer. No touch.
  - `rb_term_*` — `set_style` / `set_color` / `set_fg_rgb` /
    `set_bg_rgb` / scale / padding; line log.
  Do not mix with `rui_*` on the same FB.
- `rui_*`, `RUI_*` / `rbgfx_*`, `RBGFX_*` — tabbed page framework
  (`ui/ui.h`+`ui/gfx.h`), in the archive: chrome → group → page (one
  group's tabs at a time). Pages are caller-owned
  `rui_page_t{name,hint,draw,tick,touch,ctx,flags}` registered via
  `rui_group_add`/`rui_page_add`; dynamic/remote pages remove via
  `rui_page_remove`. All `rui_*`/`rbgfx_*` calls run on the single
  fb-owner task — never from dispatch/sub callbacks. The `rui_`/
  `rbgfx_` prefixes were chosen to avoid the `ui_*`/`gfx_*`
  collisions consumers hit with SquareLine Studio/LVGL exports and
  other gfx libs (files keep the `ui/` paths).

Reference implementations: `ports/boards/es3c28p/` + `ports/boards/ws28p/` + `ports/esp_idf.c`
(real board), `ports/bare_metal.c` (copyable stub set),
`ports/psoc_mtb.c` (ModusToolbox sketch), `ports/zpeer_null.c`
(zenoh-less builds).

### Concurrency rules

- `bsp_critical_enter/exit` — a short, nest-safe critical section
  around cross-task ring claims (`ble_nus` tx/rx, `zlink` zcmd,
  `rb_serial` tx, `zpeer` tx, `fx` channel state, `rb_send` seq).
  Producer writes + index publish happen inside; consumers release
  the read index only AFTER the slot is dispatched.
- **All transport TX is single-task.** `rb_send` (serial),
  `zpeer_put_msg` (zenoh) and `rb_ble_write` (BLE) enqueue only;
  the app task drains them in `serial_poll_rx`, `rb_zlink_poll` and
  `rb_ble_poll` respectively.
- Command-queue slots hold `RSP_MAX_PAYLOAD` (1024) so `SfxProg`
  fits on every ingress path.
- Singletons by design (call `*_init` once): `uplink`, `params`,
  `stdcmd`, `ble_nus`, `zlink`, `fx`, and `rb_serial`'s TX queue is
  process-global — one serial transport per process.

## Wire protocol summary

`protocol.h` — COBS+CRC16 frames (`0x00 [COBS] 0x00`). Uplink `0x00`
log, `0x01` heartbeat, `0x02` ResetInfo, `0x20-0x7F` telemetry,
`0x27` CmdAck, `0x28` BoardInfo (carries `fw_version` +
`proto_version` = `RSP_PROTO_VERSION`), `0x29` ParamEvent, `0x2a`
TouchEvent, `0x2b` UiEvent. Downlink `0x8*` cmds: led/fx/wave/sfx/
sfx_param/sfx_prog/mic/wifi/route/wifictl/param/time/reboot plus
`0x90` DrawCmd (remote canvas ops) and `0x91` UiCmd (remote page
lifecycle — see `middleware/drawcmd.h`/`uicmd.h` and
`docs/embedded/serial-bridge-spec.md` §5.x). Dedup window 150 ms on
type+seq+payload. `rb_abi_check(pubs, subs)` guards the `RB_MAX_*`
build contract when an app links the archive. Full spec:
`docs/embedded/serial-bridge-spec.md`.

## Footprint

Static RAM (`.bss`) when the transports are pulled: serial TX queue
~6 KB + decoder ~1 KB (`rb_serial`), BLE cmd+tx ~7.3 KB (`ble_nus`),
zenoh zcmd ~4.2 KB (`zlink`), zenoh TXQ ~6 KB (`zpeer` port). Plan
~20 KB `.bss` for a full-transport build; serial-only is ~8 KB.
Heap-free: no `malloc` anywhere in the lib.
