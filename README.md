# ROBOTOS Firmware Workshop

**Understand. Build. Flash. Explore.**

A three-hour guided exploration of embedded firmware and on-device Edge AI using ESP-IDF v6.1, Visual Studio Code, and the ROBOTOS binary SDK (`0.4.1-rc1`).

Participants open any independent ESP-IDF project under `projects/`, follow the source-code walkthrough, build, flash, monitor, and observe real hardware behavior. **No manual source edits, file creation, model training, or configuration-file edits are required.**

## Supported Boards

| Board SKU | Target | Sensors & Actuators |
|---|---|---|
| `ws28p` | ESP32-S3 | 320x240 LCD, Capacitive Touch, Audio Speaker, Physical Buttons, 6-axis IMU |
| `es3c28p` | ESP32-S3 | 320x240 LCD, Capacitive Touch, Audio Speaker, Microphone, Addressable RGB LED |

## Quick Start

1. Read [Getting Started](GETTING-STARTED.md) and the [3-Hour Lesson Plan](WORKSHOP.md).
2. Flash the verified preview firmware (`v0.4.1-rc1`, preserves NVS by default):
   ```bash
   python tools/flash_preview.py --board ws28p --port COM17
   ```
3. Open **any single folder** under `projects/` in VS Code (`File > Open Folder...`), choose the board configuration (`ws28p` or `es3c28p` where both are supported), then run **ESP-IDF: Build → Flash → Monitor**.

## Project Catalog (20 Independent Projects)

### Level 1 — Basic Firmware Development
1. [01-hello-display](projects/01-hello-display/README.md) (`ws28p`, `es3c28p`) — BSP init, board caps, SDK versions, LCD & LED
2. [02-basic-graphics](projects/02-basic-graphics/README.md) (`ws28p`, `es3c28p`) — Coordinates, RGB565, lines, shapes, arcs
3. [03-button-input](projects/03-button-input/README.md) (`ws28p`, `es3c28p`) — Debounced hardware buttons, edge counter, touch fallback
4. [04-audio-generator](projects/04-audio-generator/README.md) (`ws28p`, `es3c28p`) — 16 kHz PCM sine wave generator with touch frequency selector
5. [05-sound-and-music](projects/05-sound-and-music/README.md) (`ws28p`, `es3c28p`) — SDK VCO + ADSR DSP chain melody & sound effects

### Level 2 — Embedded UI Development
6. [06-touch-input](projects/06-touch-input/README.md) (`ws28p`, `es3c28p`) — Capacitive touch coordinates, contact state, live drawing
7. [07-ui-widgets](projects/07-ui-widgets/README.md) (`ws28p`, `es3c28p`) — `rb_screen_t`, `rb_switch_t`, `rb_slider_t`, `rb_button_t` callbacks
8. [08-dashboard](projects/08-dashboard/README.md) (`ws28p`, `es3c28p`) — `rb_gauge_t` bands + `rb_chart_t` history driven by `rb_slider_t`

### Level 3 — Sensors & Real-Time Programming
9. [09-imu-monitor](projects/09-imu-monitor/README.md) (`ws28p`) — 50 Hz 6-axis SI IMU acquisition & 3-axis live chart
10. [10-spirit-level](projects/10-spirit-level/README.md) (`ws28p`) — Gravity-based tilt bubble & dynamic-acceleration limitations
11. [11-microphone-monitor](projects/11-microphone-monitor/README.md) (`es3c28p`) — 16 kHz PCM, Peak, RMS, dBFS VU meter & waveform
12. [12-freertos-multitasking](projects/12-freertos-multitasking/README.md) (`ws28p`, `es3c28p`) — Bounded queues & strict single-owner sensor/UI/audio tasks

### Level 4 — Edge AI Development
13. [13-motion-ai-inference](projects/13-motion-ai-inference/README.md) (`ws28p`) — 50 Hz IMU ring -> TFLite Micro + ESP-NN classification
14. [14-motion-ai-callbacks](projects/14-motion-ai-callbacks/README.md) (`ws28p`) — Class-ID callbacks (`shake` audio, `circle` LCD page, `lift` chime), `ONE_SHOT` rearm
15. [15-dynamic-motion-models](projects/15-dynamic-motion-models/README.md) (`ws28p`) — Touch-selectable trained 4c and structural demo 2c/3c/5c hot-swap & invalid-model recovery
16. [16-speech-ai-inference](projects/16-speech-ai-inference/README.md) (`es3c28p`) — High-level KWS service & up to four visible score bars
17. [17-speech-ai-callbacks](projects/17-speech-ai-callbacks/README.md) (`es3c28p`) — Dynamic keyword callbacks driving LCD, audio chime & RGB LED
18. [18-ai-smart-controller](projects/18-ai-smart-controller/README.md) (`ws28p`, `es3c28p`) — Capability-aware AI + Arm/Disarm touch state machine

### Level 5 — Connected Firmware
19. [19-publish-subscribe](projects/19-publish-subscribe/README.md) (`ws28p`, `es3c28p`) — `rb_node_t` COBS+CRC16 telemetry (`0x61`) & host LED command (`0x80`)
20. [20-ai-event-telemetry](projects/20-ai-event-telemetry/README.md) (`ws28p`, `es3c28p`) — Canonical protobuf AI event stream (`RSP_MSG_ML_EVENT`, `0x2E`) decoded by host subscriber

## Learning resources

- [Learning roadmap — all 20 source code walkthroughs](docs/LEARNING-ROADMAP.md)
- [Instructor guide — teaching prompts and observation activities](docs/INSTRUCTOR-GUIDE.md)

Each project has a `SOURCE-CODE.md` companion with architecture, code walkthrough, engineering principles, runtime observations and knowledge checks.

## Documentation & Status

- [Board Configuration & Troubleshooting](docs/BOARD-CONFIGURATION.md)
- [Models & Provenance](models/README.md)
- [Workshop Tools](tools/README.md)
- [Acceptance Gates](docs/ACCEPTANCE.md)
- [Verification Status](docs/STATUS.md)

## Command-Line Build, Flash & Monitor (Windows & macOS)

If you prefer the terminal instead of the VS Code ESP-IDF extension UI, always pass `--preset <board>` (`ws28p` or `es3c28p`) so `BOARD`, `IDF_TARGET=esp32s3`, `build_<board>`, and `sdkconfig.<board>` from `CMakePresets.json` are applied automatically. Do **not** run a bare `idf.py build`.

### Windows (PowerShell)

```powershell
# Activate ESP-IDF v6.1 environment (adjust path to your installation)
. "D:\dev\esp\v6.1\esp-idf\export.ps1"

cd projects\01-hello-display
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```

### macOS (zsh / bash)

```bash
# Activate ESP-IDF v6.1 environment (adjust path to your installation)
source "$HOME/esp/v6.1/esp-idf/export.sh"

cd projects/01-hello-display
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

- **ES3C28P or mic/speech-only projects (`11`, `16`, `17`)**: replace `ws28p` with `es3c28p`.
- **Clean rebuild / switched ESP-IDF path**: if CMake reports a `CMakeCache.txt` source-directory mismatch, delete the project's `build_<board>` folder (e.g. `build_ws28p`) and run `idf.py --preset <board> build` again.
- **Exit monitor**: press `Ctrl+]` before flashing another project.
