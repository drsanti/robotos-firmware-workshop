# 04 — Audio Signal Generator

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Synthesize a real-time 16 kHz stereo int16 PCM sine wave with touch-selectable frequencies.

### Core Concepts & Theory

- **Direct Digital Synthesis (DDS):** Audio waveforms (sine, square, triangle) are generated digitally by stepping a phase accumulator at the I2S sample rate (e.g., 16 kHz) and outputting scaled PCM samples.
- **I2S DMA Streaming:** Hardware I2S transfers PCM buffers to the audio codec/amplifier via DMA so the CPU does not bit-bang samples.
- **Board Capability Guard:** Only `es3c28p` includes the speaker/codec (`BOARD_CAP_AUDIO`/`SPEAKER`); `ws28p` degrades gracefully with a status notice.

## 2. Learning Objectives

- Initialize the audio codec via `bsp_audio_init()` and `bsp_audio_volume()`.
- Generate phase-continuous `sinf()` samples in a dedicated audio task.
- Control audio parameters safely from the UI task.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board with speaker connected.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   touch ev    ┌───────────────┐   g_freq_idx    ┌──────────────┐
│  CST3xx      │ ────────────► │  UI Buttons   │ ──────────────► │  audio_task  │
│  Touch       │               │  (220..880Hz) │                 │  (sinf PCM)  │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ flush                          │ I2S
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │  ST7789 LCD   │                 │  Audio DAC   │
                               └───────────────┘                 │  (Speaker)   │
                                                                 └──────────────┘
```

### Sequence Diagram

```
Touch / UI       app_main         audio_task        Audio DAC       ST7789 LCD
    |                |                |                 |               |
    |-- tap 440Hz -->|                |                 |               |
    |                |-- g_freq_idx=1 |                 |               |
    |                |-- g_playing=1 >|                 |               |
    |                |-- rb_display_flush() --------------------------->|
    |                |                |-- sinf() PCM -->|               |
    |                |                |-- audio_write ->|               |
```

## 6. Source Code Walkthrough

- `main/main.c` opens `rb_display_t` with 4 frequency buttons (`220 Hz`, `440 Hz`, `660 Hz`, `880 Hz`) and a `PLAY TONE / MUTE` button, while `audio_task` streams 256-frame stereo PCM blocks at safe classroom volume.

## 7. SDK API Explanation

- `bsp_audio_init() / bsp_audio_volume()`: Initializes I2S/codec output and sets safe output volume (0-100).
- `bsp_audio_write()`: Writes interleaved L/R `int16_t` PCM frames to the audio output.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/04-audio-generator/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\04-audio-generator
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/04-audio-generator
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Tap `PLAY TONE` or any frequency button (`220 Hz`–`880 Hz`) to hear a clean pure sine tone; tap `MUTE` to silence output.

## 10. Runtime Experiments (No Source Edits)

- Switch between `220 Hz`, `440 Hz`, `660 Hz`, and `880 Hz` during playback and notice glitch-free phase continuity.
- Toggle `MUTE` and `PLAY TONE` repeatedly.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/04-audio-generator/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
