# 06 — Touch Input

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Read capacitive touch coordinates and contact events to draw live strokes on the LCD.

## 2. Learning Objectives

- Poll `bsp_touch_read(&smp)` for contact count, `(x, y)` coordinates, and event state.
- Distinguish `DOWN`, `CONTACT`, and `UP` transitions.
- Draw continuous capsule lines between consecutive touch points.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P capacitive touch LCD.

## 5. Architecture Diagram

```text
bsp_touch_read() -> state (DOWN/CONTACT/UP) -> rbgfx_line() / rbgfx_fill_circle() -> rbgfx_flush()
```

## 6. Source Code Walkthrough

- `main/main.c` reads `bsp_touch_read()` every 15 ms, prints coordinate and event state in the header area, and connects consecutive points with cyan lines while printing `DOWN` and `RELEASE` to serial.

## 7. SDK API Explanation

- `bsp_touch_read()`: Reads normalized landscape coordinates `(x, y)` and event flag (`0=down, 1=up, 2=contact`).

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/06-touch-input/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

Touching and dragging draws smooth cyan strokes on the LCD; lifting the finger displays `RELEASED`.

## 10. Runtime Experiments (No Source Edits)

- Drag slowly vs. fast to see how `rbgfx_line()` bridges consecutive touch samples.
- Inspect corner coordinates `(0,0)` and `(319,239)` in the status bar.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/06-touch-input/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
