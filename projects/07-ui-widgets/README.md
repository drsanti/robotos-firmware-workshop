# 07 — UI Widgets

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Build an interactive widget UI using `rb_screen_t`, `rb_layout_t`, `rb_switch_t`, `rb_slider_t`, and `rb_button_t`.

### Core Concepts & Theory

- **Retained-Mode Widget Layout:** Grouping bars, gauges, and labels with explicit bounding boxes prevents overlapping text and ensures predictable redraws.
- **Dirty-Region Efficiency:** Updating only changed widget values inside the PSRAM framebuffer keeps frame times low and UI animations smooth.
- **Readable Typography:** Computing label widths and margins before drawing guarantees text never overflows widget borders.

## 2. Learning Objectives

- Construct a static-allocated UI tree without heap widget fragmentation.
- Register change/click callbacks on switches, sliders, and buttons.
- Update board LED brightness directly from widget state.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   touch pts   ┌───────────────┐   callbacks     ┌──────────────┐
│  CST3xx      │ ────────────► │  rb_screen_t  │ ──────────────► │ sync_outputs │
│  Touch       │               │ (Sw/Btn/Slid) │                 │ (LCD + LED)  │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ flush                          │ RGB
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │  ST7789 LCD   │                 │   RGB LED    │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
CST3xx Touch      app_main         Widget Tree       sync_outputs      LCD / LED
     |                |                 |                 |               |
     |-- sample ----->|                 |                 |               |
     |                |-- feed_touch -->|                 |               |
     |                |                 |-- on_slider --->|               |
     |                |                 |                 |-- LED RGB --->|
     |                |                 |                 |-- label ----->|
     |                |-- rb_display_flush() ---------------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` arranges a title label, live status label, a 2-column row (`rb_switch_t` + `rb_button_t`), and a horizontal `rb_slider_t`. Touch events feed all widgets and callbacks update the status label and LED.

## 7. SDK API Explanation

- `rb_screen_init() / rb_layout_init() / rb_screen_reflow()`: Computes responsive pixel rectangles for every widget.
- `rb_switch_feed_touch() / rb_slider_feed_touch() / rb_button_feed_touch()`: Routes touch samples and fires user callbacks.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/07-ui-widgets/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\07-ui-widgets
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/07-ui-widgets
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Toggling `LED ON/OFF`, dragging `LEVEL` (0–100%), or tapping `Reset (50%)` updates the status line, serial log, and board LED.

## 10. Runtime Experiments (No Source Edits)

- Toggle the switch off while dragging the slider, then press `Reset (50%)` to see programmatic widget synchronization.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/07-ui-widgets/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
