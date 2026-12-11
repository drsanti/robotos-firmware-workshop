# Status

Verified build and hardware acceptance status for **ROBOTOS Firmware Workshop** (`sdk` / `preview-firmware` **`0.4.1-rc1`**).

## Summary

| Phase | Status | Evidence |
|---|---|---|
| Curriculum, catalog, layout, distribution contract | **Done** | [PROJECT-CATALOG.md](PROJECT-CATALOG.md), [LAYOUT.md](LAYOUT.md), [DISTRIBUTION.md](DISTRIBUTION.md) |
| Shared binary SDK (`sdk/`) | **Verified** | Copied from `robotos-sdk-0.4.1-rc1` (`manifest.json`, 11 static archives, public headers, `robotos_bsp` / `robotos_fw_prebuilt` / `robotos_ai_prebuilt`, notices) |
| Preview firmware (`preview-firmware/v0.4.1-rc1/`) & flash tool | **Verified (Hardware)** | Rebuilt with `RAP_MOTION_ML=ON` (`ws28p` standalone Motion ML) and `RUI_TB_VER_MAX=15` (full `v0.4.1-rc1` LCD title version); `tools/flash_preview.py` verified SHA-256 manifests and flashed both `ws28p` (`COM17`) and `es3c28p` (`COM5`) preserving NVS & `tflm_models`; verified live standalone Motion ML on `COM17` (`ready=1, running=1, runs=79`) |
| All 20 independent ESP-IDF projects (`32/32` board targets) | **Build-Verified** | All 20 projects (`32/32` targets) compiled and linked cleanly on ESP-IDF `v6.1` (`xtensa-esp32s3-elf-gcc` 15.2.0) against updated closed-source `sdk/` (`rb_ai_service_t`, `rb_ai_action_router_t`, `robotos_speech` embedded fallback) |
| Hardware walkthrough (`01`–`20` on `ws28p` & `es3c28p`) | **Hardware-Verified (`32/32`)** | All `16/16` `ws28p` targets (`01`–`10`, `12`–`15`, `18`–`20` on `COM17`) and all `16/16` `es3c28p` targets (`01`–`08`, `11`–`12`, `16`–`20` on `COM5`) flashed and booted cleanly with zero panics; `13`–`18` and `20` verified live with real IMU/Speech inference, I2S silence flush (`14`, `17`), and centered `8x16` `rbgfx` card UIs |
| Real trained IMU (4c) & Speech KWS (4c) models | **Hardware-Verified (`4c` IMU + `4c` KWS); `2c/3c/5c` demo** | Embedded real 4-class INT8 IMU model (`sdk/models/trained_imu_model.h`: `imu-gesture-4c`, `idle/shake/circle/lift`, `_Alignas(16)`) verified in `13`, `14`, `15` (default), `18`, and `20`; `tflm_models` 4-class KWS (`kws-f6b8dcdf`: `red/green/blue/_background`) verified live on `es3c28p` (`16`, `17`, `18`, `20`); `imu_demo_models.h` (`2c/3c/5c`) remains in `15` for class-count hot-swap demonstration |
| Host telemetry over USB-Serial/JTAG (`19`, `20`) | **Hardware-Verified (`ws28p` & `es3c28p`)** | Verified `19-publish-subscribe` (`0x61` telemetry + `0x80` LED toggle command) and `20-ai-event-telemetry` (`RSP_MSG_ML_EVENT` `0x2E` canonical protobuf) over `CONFIG_RSP_LINK_USB_JTAG=y` with `tools/host_event_monitor.py` on both `ws28p` (`COM17`: `mod=IMU class=idle score=0.980 infer=4373us`) and `es3c28p` (`COM5`: `mod=KWS class=green score=0.820 infer=107000us`) |
| Sustained AI stability (`5-min` dual-board run; `A07` 60-min pending) | **Hardware-Verified (5-min)** | `13-motion-ai-inference` on `ws28p` (`COM17`) completed 1,447 inferences over 300 s with 0 panics (`pre`: 2141–2196 us mean 2163.1 us; `inf`: 2910–3206 us mean 3100.6 us); `16-speech-ai-inference` on `es3c28p` (`COM5`) ran with 0 panics; full 60-min endurance (`A07`) & 180-min classroom dry run (`A10`) pending |

## Acceptance Gate Matrix

| Gate | Status | Details |
|---|---|---|
| A01 | **PASS (with model blocker)** | `sdk/` (`0.4.1-rc1`) and `preview-firmware/v0.4.1-rc1/` include complete manifests, licenses, and SHA-256 checksums; approved trained Motion 2c/3c/5c & Speech 4c models remain blocked pending maintainer approval |
| A02 | **PASS** | `32 / 32` clean ESP-IDF `v6.1` builds passed (`01`–`20` on `ws28p` and `es3c28p` as applicable) using only `../../sdk` with zero private repo dependencies |
| A03 | **PARTIAL (Preset Definitions; Partial UI Verification)** | All 20 projects have `CMakePresets.json` board profiles matching supported board metadata and isolated `build_<board>` outputs; JSON/profile consistency validated. User confirmed the board picker works in project 01; interactive VS Code verification for all remaining projects is pending. See [BOARD-CONFIGURATION.md](BOARD-CONFIGURATION.md). |
| A04 | **PASS** | `python tools/flash_preview.py --board ws28p --port COM17 --yes` and `--board es3c28p --port COM5 --yes` verified hashes, flashed cleanly, and preserved NVS |
| A05 | **PASS (`32/32` HW-verified)** | All `16/16` `ws28p` targets (`01`–`10`, `12`–`15`, `18`–`20` on `COM17`) and all `16/16` `es3c28p` targets (`01`–`08`, `11`–`12`, `16`–`20` on `COM5`) flashed and booted cleanly with zero panics |
| A06 | **PASS (`4c` IMU + `4c` KWS)** | `13`, `14`, `15` (default), `18`, and `20` run real 50 Hz IMU -> `trained_imu_model.h` (`idle/shake/circle/lift`) on `ws28p`; `16`, `17`, `18`, and `20` run real 16 kHz KWS (`kws-f6b8dcdf`: `red/green/blue/_background`) on `es3c28p`; `15` also embeds `2c/3c/5c` structural demo models |
| A07 | **PARTIAL (5-min verified)** | 300 s simultaneous run verified on `ws28p` (`COM17`: 1,447 inferences, 0 panics, mean `pre=2163.1us` `inf=3100.6us`) and `es3c28p` (`COM5`: 0 panics); full 60-minute endurance run pending |
| A08 | **PASS** | `tools/host_event_monitor.py` decodes COBS + CRC-16/XMODEM frames (`0x61`, `0x70`, `0x2E` protobuf) and sends `0x80` LED toggle commands; verified live on both `ws28p` (`COM17`) and `es3c28p` (`COM5`) for both `19` and `20` |
| A09 | **PASS** | All 20 project `README.md` files and root `README.md` authored and aligned with actual source code and APIs |
| A10 | **NOT RUN** | Full 180-minute human dry run pending |
| A11 | **PASS (Windows/ESP-IDF v6.1)** | Verified on Windows 11 with ESP-IDF `v6.1` (`xtensa-esp32s3-elf` 15.2.0); no CI workflows modified and no unverified release published |
