# 16 — Speech AI Inference

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Run on-device keyword spotting through `rb_ai_service_t` and visualize up to four class score bars plus microphone level.

### Core Concepts & Theory

- **Audio Framing & MFCC/Spectrograms:** Continuous 16 kHz PCM audio is sliced into overlapping windows and transformed into spectral features for Keyword Spotting (KWS).
- **Voice Activity Detection (VAD):** Gating or pairing KWS with energy/VAD reduces false wakeups in quiet environments.
- **Real-Time Deadline:** Feature extraction + inference must finish faster than the frame hop interval to avoid audio buffer overruns.

## 2. Learning Objectives

- Initialize the microphone KWS service without a host connection.
- Query active model identity and class metadata via `rb_ai_get_active_package()`.
- Observe classification callbacks, microphone level and speech diagnostics.

## 3. Supported Boards

- ES3C28P only (`es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, ES3C28P board (onboard microphone).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   16 kHz PCM  ┌───────────────┐   DS-CNN KWS    ┌──────────────┐
│  I2S Mic     │ ────────────► │ rb_ai_service │ ──────────────► │ on_speech_ev │
│ (ES3C28P)    │               │ (Audio + KWS) │                 │ (g_last_ev)  │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ dBFS / peak                    │ scores
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │  VU Meter     │ ──────────────► │  ST7789 LCD  │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
I2S Mic       rb_ai_service     on_speech_ev      app_main        ST7789 LCD
   |                |                |               |                |
   |-- 16 kHz PCM ->|                |               |                |
   |                |-- DS-CNN KWS   |               |                |
   |                |-- keyword ev ->|               |                |
   |                |                |-- g_last_ev ->|                |
   |                |<- get_audio_level() -----------|                |
   |                |                |               |-- draw VU+bars>|
```

## 6. Source Code Walkthrough

- `main/main.c` creates the KWS service with microphone gain 75, subscribes to results and starts inference, reads active model metadata, and draws up to four class scores and a segmented audio meter.

## 7. SDK API Explanation

- `rb_ai_service_create()` / `rb_ai_service_start()` / `rb_ai_on_result()`: Configure KWS and observe inference results.
- `rb_ai_get_active_package()` / `rb_ai_service_get_audio_level()` / `rb_speech_get_snapshot()`: Inspect class metadata, audio level and runtime diagnostics.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/16-speech-ai-inference/` (not the repository root).
2. This project defaults automatically to **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\16-speech-ai-inference
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/16-speech-ai-inference
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD displays `16 Speech AI`, the top recognized keyword, and live percentage bars for up to four classes in the active model.

## 10. Runtime Experiments (No Source Edits)

- Check the active model ID and class list. Speak supported keywords (e.g. red, green and blue for the verified deployed model) and compare the score bars and audio level.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/16-speech-ai-inference/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
