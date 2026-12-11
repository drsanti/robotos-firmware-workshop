# 08 — Dashboard

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Combine `rb_gauge_t`, `rb_chart_t`, and `rb_slider_t` into a live visual instrument dashboard.

### Core Concepts & Theory

- **Multi-Peripheral Aggregation:** Combines capabilities, live telemetry, and status cards into a single cohesive screen.
- **Capability-Aware Panels:** Dynamically renders IMU panels on `ws28p` or audio/mic panels on `es3c28p` based on `bsp_caps()`.
- **Paced Refresh Loop:** Decoupling sensor sampling from display flushes prevents SPI LCD writes from starving time-critical tasks.

## 2. Learning Objectives

- Configure `rb_gauge_t` warning and danger color bands (`65%`, `85%`).
- Feed a ring-buffered `rb_chart_t` (`RB_CHART_MODE_HISTORY`).
- Drive multiple visual instruments from a single interactive setpoint.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   setpoint    ┌───────────────┐   g_setpoint    ┌──────────────┐
│  CST3xx      │ ────────────► │  rb_slider_t  │ ──────────────► │  rb_gauge_t  │
│  Touch       │               │  (0..100%)    │                 │  (Load %)    │
└──────────────┘               └───────┬───────┘                 └──────────────┘
                                       │ 100 ms sample
                                       ▼
                               ┌───────────────┐     flush       ┌──────────────┐
                               │  rb_chart_t   │ ──────────────► │  ST7789 LCD  │
                               │ (180 history) │                 │  (320x240)   │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
CST3xx Touch      app_main         rb_slider_t      Gauge / Chart     ST7789 LCD
     |                |                 |                 |               |
     |-- drag ------->|                 |                 |               |
     |                |-- feed_touch -->|                 |               |
     |                |                 |-- on_change --->|               |
     |                |-- every 100ms: push_frame() ----->|               |
     |                |-- rb_display_flush() ---------------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` places a horseshoe gauge and a 180-sample history chart side-by-side above a full-width `SETPOINT` slider. Every 100 ms the current setpoint is pushed to the chart.

## 7. SDK API Explanation

- `rb_gauge_set_bands()`: Automatically transitions gauge fill color at warning and danger thresholds.
- `rb_chart_push_frame()`: Appends one time-step to the chart history buffer.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/08-dashboard/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\08-dashboard
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/08-dashboard
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Dragging `SETPOINT` updates the horseshoe gauge needle/arc and plots a live step response curve on the chart; crossing 65% and 85% changes gauge band colors.

## 10. Runtime Experiments (No Source Edits)

- Sweep the slider smoothly between 10%, 75%, and 95% to observe normal, warning, and danger bands plus the history trace.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/08-dashboard/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
