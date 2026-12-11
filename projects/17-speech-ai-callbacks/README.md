# 17 — Speech AI Callbacks

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Connect recognized speech keywords to real LCD, audio chime, and RGB LED actions using stable class IDs.

### Core Concepts & Theory

- **Keyword-to-Callback Dispatch:** Maps recognized speech classes (`yes`, `no`, `stop`, etc.) and confidence scores directly to application callbacks.
- **Debounce Across Consecutive Windows:** A spoken word spans multiple sliding audio windows; edge-triggering or cooldowns ensure one command fires once.
- **Latency & Feedback:** Immediate visual/LED confirmation lets users feel responsive hands-free voice control.

## 2. Learning Objectives

- Subscribe dynamically to all `RB_AI_ROLE_COMMAND` classes via `rb_ai_on_class_id()`.
- Trigger RGB LED (`bsp_led_rgb`), LCD color swatch, and audio chime feedback.
- Observe utterance gating and cooldown behavior.

## 3. Supported Boards

- ES3C28P only (`es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, ES3C28P board (microphone, LCD, speaker, RGB LED).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   class_id    ┌───────────────┐   g_beep_req    ┌──────────────┐
│ rb_ai_service│ ────────────► │ on_keyword_cb │ ──────────────► │  audio_task  │
│ (KWS Engine) │               │(red/grn/blu)  │                 │ (880 Hz DAC) │
└──────────────┘               └───────┬───────┘                 └──────────────┘
                                       │ rgb + banner
                                       ▼
                               ┌───────────────┐
                               │  RGB LED &    │
                               │  ST7789 LCD   │
                               └───────────────┘
```

### Sequence Diagram

```
I2S Mic       rb_ai_service     on_keyword_cb     audio_task      LCD & RGB LED
   |                |                 |               |                 |
   |-- speech ----->|                 |               |                 |
   |                |-- "green" ----->|               |                 |
   |                |                 |-- bsp_led_rgb(0,128,0) -------->|
   |                |                 |-- g_beep_req >|                 |
   |                |                 |               |-- play 880 Hz   |
   |                |                 |-- update banner + hits -------->|
```

## 6. Source Code Walkthrough

- `main/main.c` discovers active command classes at runtime, registers `on_keyword_cb` for each command class, and maps `red`/`green`/`blue`/`off` (or `start`/`stop`/`next`) to RGB LED + LCD swatch colors and a short chime.

## 7. SDK API Explanation

- `bsp_led_rgb(r, g, b)`: Sets the onboard addressable/PWM RGB LED color.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/17-speech-ai-callbacks/` (not the repository root).
2. This project defaults automatically to **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\17-speech-ai-callbacks
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/17-speech-ai-callbacks
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Recognizing a supported command such as `red`, `green` or `blue` changes the RGB LED color, updates the large LCD color swatch and `RGB / HITS / AUDIO` mini cards, and plays a brief confirmation tone.

## 10. Runtime Experiments (No Source Edits)

- Check the active model vocabulary. Say supported color commands with a pause between them and observe the RGB LED, LCD swatch, and hit counter. `off` is only applicable if the active model supports it.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/17-speech-ai-callbacks/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
