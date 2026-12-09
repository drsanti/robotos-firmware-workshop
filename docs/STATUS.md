# Status

Verified build and hardware acceptance status for **ROBOTOS Firmware Workshop** (`sdk` / `preview-firmware` **`0.4.1-rc1`**).

## Summary

| Phase | Status | Evidence |
|---|---|---|
| Curriculum, catalog, layout, distribution contract | **Done** | [PROJECT-CATALOG.md](PROJECT-CATALOG.md), [LAYOUT.md](LAYOUT.md), [DISTRIBUTION.md](DISTRIBUTION.md) |
| Shared binary SDK (`sdk/`) | **Verified** | Copied from `robotos-sdk-0.4.1-rc1` (`manifest.json`, 11 static archives, public headers, `robotos_bsp` / `robotos_fw_prebuilt` / `robotos_ai_prebuilt`, notices) |
| Preview firmware (`preview-firmware/v0.4.1-rc1/`) & flash tool | **Verified (Hardware)** | Rebuilt with `RAP_MOTION_ML=ON` (`ws28p` standalone Motion ML) and `RUI_TB_VER_MAX=15` (full `v0.4.1-rc1` LCD title version); `tools/flash_preview.py` verified SHA-256 manifests and flashed both `ws28p` (`COM17`) and `es3c28p` (`COM5`) preserving NVS & `tflm_models`; verified live standalone Motion ML on `COM17` (`ready=1, running=1, runs=79`) |
| All 20 independent ESP-IDF projects (`32/32` board targets) | **Build-Verified** | All 20 projects (`32/32` targets) compiled and linked cleanly on ESP-IDF `v6.1` (`xtensa-esp32s3-elf-gcc` 15.2.0) against updated closed-source `sdk/` (`rb_ai_service_t`, `rb_ai_action_router_t`, `robotos_speech` embedded fallback) |
| Hardware walkthrough (`01`–`20` on `ws28p` & `es3c28p`) | **Hardware-Verified (`30/32`)** | All `16/16` `ws28p` targets (`01`–`10`, `12`–`15`, `18`–`20`) and `14/14` tested `es3c28p` targets (`01`–`08`, `11`–`12`, `16`–`19`) flashed and booted cleanly with zero panics (`rb_display_open` stack-init bug fixed in `ui/term.c`); `20` on `es3c28p` uses UART0 (`CONFIG_RSP_LINK_USB_JTAG=n`) |
| Approved trained Motion (2c/3c/5c) & Speech 4c models | **Blocked** | `models/motion/imu_demo_models.h` holds deterministic structural demo FlatBuffers (`2c`/`3c`/`5c`). Approved trained Motion (`rotate/shake`, `idle/rotate/shake`, `idle/rotate/shake/walk/run`) and 4c Speech (`background/start/stop/next`) models await maintainer provisioning; `es3c28p` currently uses the embedded 6-class trained KWS model (`red/green/blue/off/_silence_/_unknown_`) |
| Host telemetry over USB-Serial/JTAG (`19`, `20`) | **Hardware-Verified (`20` on `ws28p`)** | Updated `20-ai-event-telemetry` & `tools/host_event_monitor.py` to publish/decode canonical protobuf `robotos.envelope.v1.Envelope` + `robotos.ai.v1.ClassificationEvent` on `RSP_MSG_ML_EVENT` (`0x2E`) via `CONFIG_RSP_LINK_USB_JTAG=y` (verified live on `ws28p` `COM17`: `mod=IMU class=idle score=0.875`); `es3c28p` (`COM5`) uses UART0 (`CONFIG_RSP_LINK_USB_JTAG=n`) |
| Sustained AI stability (`5-min` dual-board run; `A07` 60-min pending) | **Hardware-Verified (5-min)** | `13-motion-ai-inference` on `ws28p` (`COM17`) completed 1,447 inferences over 300 s with 0 panics (`pre`: 2141–2196 us mean 2163.1 us; `inf`: 2910–3206 us mean 3100.6 us); `16-speech-ai-inference` on `es3c28p` (`COM5`) ran with 0 panics; full 60-min endurance (`A07`) & 180-min classroom dry run (`A10`) pending |

## Acceptance Gate Matrix

| Gate | Status | Details |
|---|---|---|
| A01 | **PASS (with model blocker)** | `sdk/` (`0.4.1-rc1`) and `preview-firmware/v0.4.1-rc1/` include complete manifests, licenses, and SHA-256 checksums; approved trained Motion 2c/3c/5c & Speech 4c models remain blocked pending maintainer approval |
| A02 | **PASS** | `32 / 32` clean ESP-IDF `v6.1` builds passed (`01`–`20` on `ws28p` and `es3c28p` as applicable) using only `../../sdk` with zero private repo dependencies |
| A03 | **PASS (Config Ready)** | Every project includes `.vscode/extensions.json`, `.vscode/settings.json`, and `.vscode/esp_idf_project_configuration.json` with separate `build_<board>` and `sdkconfig.<board>` outputs; interactive VS Code UI click-through pending |
| A04 | **PASS** | `python tools/flash_preview.py --board ws28p --port COM17 --yes` and `--board es3c28p --port COM5 --yes` verified hashes, flashed cleanly, and preserved NVS |
| A05 | **PASS (`30/32` HW-verified)** | All `16/16` `ws28p` targets (`01`–`10`, `12`–`15`, `18`–`20` on `COM17`) and `14/14` `es3c28p` targets (`01`–`08`, `11`–`12`, `16`–`19` on `COM5`) flashed and booted cleanly with zero panics; `20-ai-event-telemetry` on `es3c28p` builds cleanly and uses UART0 (`CONFIG_RSP_LINK_USB_JTAG=n`) |
| A06 | **PARTIAL** | `13-motion-ai-inference` executed real 50 Hz IMU ring -> `rb_ai_feed_imu()` -> TFLM+ESP-NN on `ws28p` (`pre=2121us inf=3092us`); `16-speech-ai-inference` booted standalone KWS on `es3c28p`; trained Motion 2c/3c/5c models remain blocked |
| A07 | **PARTIAL (5-min verified)** | 300 s simultaneous run verified on `ws28p` (`COM17`: 1,447 inferences, 0 panics, mean `pre=2163.1us` `inf=3100.6us`) and `es3c28p` (`COM5`: 0 panics); full 60-minute endurance run pending |
| A08 | **PARTIAL** | `tools/host_event_monitor.py` implements COBS + CRC-16/XMODEM decoding for `'RBAE'` (`0x70`) and telemetry (`0x61`); live USB-Serial/JTAG frame capture requires `RSP_LINK_USB_JTAG=1` or UART0 adapter |
| A09 | **PASS** | All 20 project `README.md` files and root `README.md` authored and aligned with actual source code and APIs |
| A10 | **NOT RUN** | Full 180-minute human dry run pending |
| A11 | **PASS (Windows/ESP-IDF v6.1)** | Verified on Windows 11 with ESP-IDF `v6.1` (`xtensa-esp32s3-elf` 15.2.0); no CI workflows modified and no unverified release published |
