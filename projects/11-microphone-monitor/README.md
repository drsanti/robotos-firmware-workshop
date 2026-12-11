# 11 — Microphone & Audio Visualization

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Capture 16 kHz microphone PCM audio, compute peak/RMS/dBFS, and render a live VU meter and waveform.

### Core Concepts & Theory

- **I2S Microphone Capture (`es3c28p`):** Captures 16-bit PCM audio frames continuously via I2S DMA.
- **DC Offset Removal & RMS Energy:** Subtracting the frame mean removes microphone bias before computing $\text{RMS} = \sqrt{\frac{1}{N}\sum x_i^2}$ and dBFS.
- **Peak Hold with Decay:** Displaying an instantaneous bar plus a slowly decaying peak marker makes transient claps and speech easy to read.

## 2. Learning Objectives

- Check `BOARD_CAP_MIC` and enable codec ADC via `bsp_mic_enable(1)`.
- Read stereo `int16_t` PCM frames with `bsp_audio_read()`.
- Compute Peak, RMS, and `dBFS = 20*log10(RMS/32768)` and render a waveform oscilloscope, 24-segment VU meter, and parameter cards (`rbgfx`).

## 3. Supported Boards

- ES3C28P only (`es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, ES3C28P board (onboard microphone).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   16 kHz PCM  ┌───────────────┐   peak/RMS/dBFS ┌──────────────┐
│  I2S Mic     │ ────────────► │   app_main    │ ──────────────► │   PSRAM FB   │
│ (ES3C28P)    │               │  (DSP stats)  │                 │ (Wave + VU)  │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ every 500 ms                   │ flush
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │ Serial Monitor│                 │  ST7789 LCD  │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
app_main          I2S Mic          DSP Stats         PSRAM FB       ST7789 LCD
   |                 |                 |                |              |
   |-- audio_read -->|                 |                |              |
   |<- 256 frames ---|                 |                |              |
   |-- compute peak/RMS/dBFS --------->|                |              |
   |<- wave + vu_norm -----------------|                |              |
   |-- draw scope + 24-seg VU ------------------------->|              |
   |-- rbgfx_flush() ------------------------------------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` initializes the audio codec (`bsp_audio_init()`), enables the microphone with 75% PGA gain, reads 256-frame blocks, and renders an infographic with a live waveform oscilloscope, 24-segment VU meter with peak-hold, and `PEAK` / `RMS` / `dBFS` cards.

## 7. SDK API Explanation

- `bsp_mic_enable() / bsp_mic_gain() / bsp_audio_read()`: Configures and reads 16 kHz microphone PCM frames.
- `rbgfx_fill_round_rect()` / `rbgfx_line()`: Draw the application-computed segmented meter and waveform. Peak-hold decay is implemented in `main.c`.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/11-microphone-monitor/` (not the repository root).
2. This project defaults automatically to **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\11-microphone-monitor
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/11-microphone-monitor
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Speaking or clapping near the ES3C28P lights up the segmented dBFS VU meter and draws live acoustic waveforms on the chart.

## 10. Runtime Experiments (No Source Edits)

- Compare quiet room baseline (measure the actual dBFS), normal speech, and a sharp clap (observe peak-hold decay).

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/11-microphone-monitor/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
