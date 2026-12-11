# 03 — Switch & Button Input

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Read physical buttons with 30 ms software debouncing, edge counting, and capability-aware touch fallback.

### Core Concepts & Theory

- **Mechanical Contact Bounce:** Physical push-buttons bounce electrically for 5–20 ms on press and release, causing false multiple counts if sampled directly.
- **Software Debouncing with Monotonic Time:** `bsp_mono_ns()` provides a wrap-safe nanosecond clock; requiring the raw state to remain stable for 30 ms (`30,000,000 ns`) filters bounce without blocking.
- **Edge vs. Level Detection:** Incrementing counters only on the rising transition (`pressed && !prev`) avoids repeated triggers while a button is held down.

## 2. Learning Objectives

- Inspect `BOARD_CAP_BTN` before reading `bsp_buttons()`.
- Implement a 30 ms software debounce state machine in nanoseconds (`bsp_mono_ns()`).
- Detect rising (press) and falling (release) edges cleanly.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P (hardware buttons) or ES3C28P (touch fallback).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   raw mask    ┌───────────────┐   edge events   ┌──────────────┐
│ bsp_buttons()│ ────────────► │   30 ms       │ ──────────────► │  ST7789 LCD  │
│ (HW Buttons) │               │   Debounce    │                 │  & RGB LED   │
└──────────────┘               │   & Counter   │                 └──────────────┘
┌──────────────┐   touch ptr   │               │   printf()      ┌──────────────┐
│ bsp_touch()  │ ────────────► │               │ ──────────────► │ Serial Log   │
└──────────────┘               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
app_main       HW Buttons / Touch      Debounce Logic      LCD & RGB LED
   |                   |                     |                   |
   |-- poll 10 ms ---->|                     |                   |
   |<- raw / touch ----|                     |                   |
   |-- feed sample ------------------------->|                   |
   |                   |                     |-- 30 ms stable? ->|
   |<- press/release edge -------------------|                   |
   |-- draw PRESSED/RELEASED + LED ----------------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` polls `bsp_buttons()` every 10 ms on boards with `BOARD_CAP_BTN`, applies a 30 ms stability filter, increments press/release counters, and also mirrors screen taps so ES3C28P participants can test edge counting.

## 7. SDK API Explanation

- `bsp_buttons()`: Returns active-low debounced hardware button bitmask.
- `bsp_mono_ns()`: Returns monotonic nanosecond timestamp for timing and debounce.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/03-button-input/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\03-button-input
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/03-button-input
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD shows `RELEASED` (gray) or `PRESSED` (green) along with press/release edge counts. Pressing the button or tapping the screen increments the counters and brightens the LED.

## 10. Runtime Experiments (No Source Edits)

- Press and hold for 2 seconds, then release quickly; verify press and release counts increase by exactly 1.
- Tap rapidly to verify clean edge counting without contact bounce.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/03-button-input/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
