# librobotos_fw changelog

## 0.4.1-rc1 — stabilization, unified AI runtime & binary workshop SDK

- Fixed `robotos_ai` runtime bugs: transactional model replacement preserving the active model on failure, proper dispatcher task exit synchronization in `rb_ai_destroy`, subscription persistence across `stop()`/`start()`, refcounted `in_flight` + magic/handle validation for safe concurrent and self-unsubscribe, inference vs stop/swap race checks, and disarmed initial state for no-background `ONE_SHOT` models.
- Added global `rb_tflm_global_lock()`/`rb_tflm_global_unlock()` across `robotos_tflm`, `robotos_ai`, and `robotos_ml` (`ml_tflite_v2`); updated `rb_speech_result_cb_t` to emit full class score vectors plus active model identity/class metadata queries.
- Fixed FlatBuffer vtable offset sign in `scripts/gen_sample_imu_model.py` and regenerated `imu_demo_models.h` (`2c`, `3c`, `5c`); verified end-to-end `5c` IMU TFLM execution and transactional hot-swap on `ws28p`.
- Completed `scripts/package_sdk.py` (`robotos_fw_prebuilt`, `robotos_ai_prebuilt`, `robotos_bsp`, all 10 required static archives, public headers, `models/`, strict missing-lib check, and `--zip`) and added 10 complete ESP-IDF workshop applications under `examples/sdk_workshop/`.

## 0.4.0 — unified RAP/UI v2 firmware + production Edge AI SDK

- Reconciled `0.3.59` RAP, UI v2 (`ui/theme.c`, `ui/gallery.c`, `ui/rap_*`), Motion ML, and P0 diagnostics/UI-owner work onto `main`.
- Added `robotos_ai` component (`robotos_sdk.h`, `robotos_ai.h`, `robotos_ai_model.h`, `robotos_ai_proto.h`) supporting dynamic 2–16 classes, arbitrary tensor ordering, zero/one/multiple backgrounds, idle-as-activity, `ONE_SHOT`/`STATE_TRANSITION`/`COOLDOWN_REPEAT`/`SPEECH_UTTERANCE` policies, SHA-256 package validation, global ESP-NN serialization, bounded async dispatch, and nanopb `robotos.ai.v1.ClassificationEvent` envelopes.
- Decoupled `robotos_speech` (`rb_speech_set_result_cb`, optional `node == NULL` offline mode).
- Unified manifest-driven binary SDK packager (`scripts/package_sdk.py`) with separate core/AI prebuilt components and automated leak scan.
- Verified on `ws28p` (`COM17`) and `es3c28p` (`COM5`) with ESP-IDF v6.1.0, `examples/sdk_hw_verify`, and `robotos-studio/scripts/ws28p_hw_probe.py`.

## 0.3.5 — keep microphone and UI BLE publishers enabled

- Apply BLE stream opt-in after audio, LED and UI publishers are initialized.
  Their uplink binding previously cleared BLE flags set by network startup,
  leaving enabled microphone levels on USB only. Raw PCM remains USB only.
- Retain the 0.3.4 small-MTU fragmentation and IMU batching fixes.

## 0.3.4 — BLE support for default-MTU clients

- Split outbound COBS frames across notifications of at most ATT_MTU-3 bytes,
  including IMU batches and command replies. Default-MTU clients can stream
  IMU data without the previous untransmittable-frame queue overflow.
- Retain the unsent fragment on radio backpressure; never interleave frames or
  retransmit an accepted prefix. Disconnect cancels the old partial frame.
- Preserve larger-MTU batching and priority replies between complete frames.
- Coalesce small-MTU IMU samples for at most 60 ms, reducing notification
  overhead instead of sending two notifications for each sample.
- Regression coverage includes 50 Hz streams at MTU 23/39/185/517, fragmented
  control messages, failed middle fragments, MTU changes and reconnects.

## 0.3.3 — boot screen and title bar with the firmware version

- Boot screen (`ui/splash.{h,c}`, new `rui_splash_*` API): logo ring with a spinning arc,
  ROBOTOS at 3x, `firmware vX.Y.Z  <board>`, a progress bar and the real boot step under it
  (display, audio, motion sensor on IMU boards, Bluetooth, WiFi). Problems that do not stop
  the boot (audio codec missing, no IMU data) show in amber for 1.5 s; WiFi is never a
  warning (the first join often fails once) - it shows `WiFi: connecting/retrying <ssid>` in
  grey and the ready line shows the IP. It never delays the firmware: it runs on the UI task,
  ends by 9 s at most, and a tap,
  a button or any host DrawCmd/UiCmd ends it at once.
- Boot sound when the boot screen ends: a short soft rising chime (C5-E5-G5-C6), or a gentle
  falling pair if a boot step had a problem. Volume 3 %, like the button clicks. New SfxCmd
  presets 11 (boot ready) and 12 (boot problem); presets 0-10 are unchanged.
- Title bar: fixed columns 8 px apart - `ROBOTOS` x4, `v0.3.3` x64 (new
  `rui_status_t.fw_version`), uptime x124, `LNK` x196, `AUD` x228, `WIF` x260, four signal
  bars x288 instead of the dBm number (a 4-character `-100` overlapped the LED dot), LED dot
  x311. Tapping ROBOTOS or the version cycles groups.
- Footer: the page counter is right-aligned to x312 and the hint is cut with `..` before it
  (long hints overlapped `N/M`).
- WiFi on es3c28p: the scan returns the RSSI in dBm (always negative when the AP is seen) but
  bring-up treated any negative value as a driver error and never joined; only -1 is an error now.
  The radio no longer calls esp_wifi_connect() on STA_START (it broke scans with
  ESP_ERR_WIFI_STATE) and the driver keeps its config in RAM; joins happen only from
  bsp_wifi_connect(). Boards that joined only through that STA_START path (ws28p) now join
  through the normal bring-up.

## 0.3.2 — ASCII-only screen text

- The 8x16 font has ASCII only: the HOST page title (`host screen — NAME`) and the NET page
  hint showed `???` for the em dash / middle dot. Both now use `-`.

## 0.3.1 — native thick lines for host drawing

- DrawCmd: `DRAW_LINE` (op 7) draws (x, y) → (w, h) with `thickness` px (new DrawOp field 9),
  round caps; `rbgfx_line()` in ui/gfx. `RSP_PROTO_VERSION` 3. Old hosts are unaffected;
  new hosts check BoardInfo.proto_version >= 3 before using it (robot-arm animation in
  the KMUTT ND69 week 09 labs: a 2-link arm is ~5 ops instead of ~40).
- UiCmd LIST also republishes BoardInfo at once, so a host learns caps and
  `proto_version` immediately instead of waiting for the ~10-30 s BoardInfo tick.

## Unreleased — touch events + post-0.3.0 work

- `middleware/drawcmd.{h,c}` + `DrawCmd` (msg `0x90`, tail
  `display/draw/cmd`) — host-driven display: batched gfx ops decode
  on the dispatch task into a SPSC ring, render on the UI task. The
  host canvas is a real UI page ("RMT" tab) — `mode` selects between
  it and the local pages edge-triggered; ops render only while RMT
  is front, and the local user can always tab away
- `ui/page_rmt.c` — the host-screen page (body = pure DrawCmd canvas)
- `gfx_blit` — RGB565 blit into the framebuffer with dirty tracking

**Breaking**
- `bsp_touch(x,y)` replaced by `bsp_touch_read(sample)` —
  multi-point + gesture. Ports return a `bsp_touch_sample_t`
  (≤ RB_TOUCH_MAX_POINTS=2 contacts with raw event flags + normalized
  gesture id); chip register decode stays port-side

**Added**
- `middleware/touch.{h,c}` — `touch_t` edge detector: nearest-
  neighbor id stability across slot shifts, DOWN/UP immediate,
  MOVE deadbanded + rate-capped (defaults 2 px / 60 Hz), fans out
  to a local sink (UI) + `uplink` (wire)
- `TouchEvent`/`TouchPoint`/`TouchEv`/`TouchGesture` on the wire
  (msg `0x2a`, tail `input/touch`); bridge republishes to zenoh;
  web SDK decodes it

## 0.3.0 — library-ship hardening pass

**Breaking**
- `rb_status_t` is now `-errno` (was positive enum) — `if (rc < 0)`
  catches failures everywhere
- `protocol.h` moved from `serial-bridge/` into `firmware-esp32-s3-dev/` —
  include it as `"protocol.h"` with `firmware-esp32-s3-dev/` on `-I`
- `RB_MAX_PUBS/SUBS` are archive-ABI-frozen — must match the built
  `.a`; retuning requires a source rebuild

**Added**
- `rb_version.h` + `rb_fw_version()` — build identity; `BoardInfo`
  now carries `fw_version` (proto field 7)
- `ports/zpeer_null.c` — serial-only consumers link without zenoh
- `ports/esp32s3_ble.h` — the BLE port API has a real header
- `bsp_critical_enter/exit` in `bare_metal.c`/`psoc_mtb.c` (the
  templates previously failed to link)
- `extern "C"` on `uplink`/`params`/`stdcmd`/`ble_nus`/`zlink`/`fx`
  headers — C++ consumers compile clean

**Fixed**
- `fx_led`/`fx_sfx` cross-task state now under `bsp_critical_*`;
  `rb_send` seq bump is atomic; `rb_ble_poll` NULL-guards the TX
  callback; `rb_ble_feed` buffer is static (was ~1 KB stack on the
  BLE host task)
- Component no longer `REQUIRES zenoh_pico`/driver components — the
  lib is freestanding; `RSP_LINK_USB_JTAG` moved to `main` PRIVATE
- Removed dead `ports/es8311/` (codec init lives in
  `esp32s3_audio.c`)

## Prior releases

Pre-library history is in git — the firmware was previously an
in-tree example, not a shipped artifact.
