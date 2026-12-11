# 06 — Touch Input

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Read capacitive touch coordinates and contact events to draw live strokes on the LCD.

### Core Concepts & Theory

- **Capacitive / Resistive Touch Polling:** Touch coordinates are read over I2C and mapped to LCD pixel coordinates (`0..319`, `0..239`).
- **Touch State Machine:** Tracking `DOWN`, `MOVE`, and `UP` transitions enables hit-testing buttons, sliders, and freehand drawing.
- **Coordinate Orientation Alignment:** Touch controller axes must match the LCD rotation configured in `bsp_init()`.

## 2. Learning Objectives

- Poll `bsp_touch_read(&smp)` for contact count, `(x, y)` coordinates, and event state.
- Distinguish `DOWN`, `CONTACT`, and `UP` transitions.
- Draw continuous capsule lines between consecutive touch points.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P capacitive touch LCD.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   x, y, ev    ┌───────────────┐   line/dot      ┌──────────────┐
│  CST3xx      │ ────────────► │   app_main    │ ──────────────► │   PSRAM FB   │
│  Touch       │               │  (15 ms loop) │                 │  (RGB565)    │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ printf()                       │ flush
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │ Serial Monitor│                 │  ST7789 LCD  │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
CST3xx Touch      app_main         PSRAM FB        ST7789 LCD      Serial
     |                |                |               |             |
     |-- touch_read ->|                |               |             |
     |<- x, y, DOWN --|                |               |             |
     |                |-- draw dot --->|               |             |
     |                |-- rbgfx_flush() -------------->|             |
     |                |-- printf("TOUCH DOWN ...") ----------------->|
     |<- UP event ----|                |               |             |
     |                |-- RELEASED --->|               |             |
     |                |-- rbgfx_flush() -------------->|             |
```

## 6. Source Code Walkthrough

- `main/main.c` reads `bsp_touch_read()` every 15 ms, prints coordinate and event state in the header area, and connects consecutive points with cyan lines while printing `DOWN` and `RELEASE` to serial.

## 7. SDK API Explanation

- `bsp_touch_read()`: Reads normalized landscape coordinates `(x, y)` and event flag (`0=down, 1=up, 2=contact`).

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/06-touch-input/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\06-touch-input
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/06-touch-input
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Touching and dragging draws smooth cyan strokes on the LCD; lifting the finger displays `RELEASED`.

## 10. Runtime Experiments (No Source Edits)

- Drag slowly vs. fast to see how `rbgfx_line()` bridges consecutive touch samples.
- Inspect corner coordinates `(0,0)` and `(319,239)` in the status bar.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/06-touch-input/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
