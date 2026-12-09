# 04 — Audio Signal Generator

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Synthesize a real-time 16 kHz stereo int16 PCM sine wave with touch-selectable frequencies.

## 2. Learning Objectives

- Initialize the audio codec via `bsp_audio_init()` and `bsp_audio_volume()`.
- Generate phase-continuous `sinf()` samples in a dedicated audio task.
- Control audio parameters safely from the UI task.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board with speaker connected.

## 5. Architecture Diagram

```text
UI task (touch buttons -> g_freq_idx / g_playing) ---> Audio task (16 kHz sinf PCM -> bsp_audio_write)
```

## 6. Source Code Walkthrough

- `main/main.c` opens `rb_display_t` with 4 frequency buttons (`220 Hz`, `440 Hz`, `660 Hz`, `880 Hz`) and a `PLAY TONE / MUTE` button, while `audio_task` streams 256-frame stereo PCM blocks at safe classroom volume.

## 7. SDK API Explanation

- `bsp_audio_init() / bsp_audio_volume()`: Initializes I2S/codec output and sets safe output volume (0-100).
- `bsp_audio_write()`: Writes interleaved L/R `int16_t` PCM frames to the audio output.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/04-audio-generator/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

Tap `PLAY TONE` or any frequency button (`220 Hz`–`880 Hz`) to hear a clean pure sine tone; tap `MUTE` to silence output.

## 10. Runtime Experiments (No Source Edits)

- Switch between `220 Hz`, `440 Hz`, `660 Hz`, and `880 Hz` during playback and notice glitch-free phase continuity.
- Toggle `MUTE` and `PLAY TONE` repeatedly.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/04-audio-generator/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
