# 10 — Digital Spirit Level

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Compute conventional pitch/roll tilt angles from gravity and compare static physics vs. dynamic motion.

### Core Concepts & Theory

- **Gravity Projection & Tilt Math:** From stationary accelerometer axes, $\text{roll} = \operatorname{atan2}(a_y, a_z)$ and $\text{pitch} = \operatorname{atan2}(-a_x, \sqrt{a_y^2 + a_z^2})$.
- **Why `atan2`:** Handles all quadrants cleanly and avoids singularities near $\pm 90^\circ$.
- **Exponential Low-Pass Smoothing:** Filtering raw acceleration reduces micro-vibration jitter so the virtual bubble moves smoothly.

## 2. Learning Objectives

- Compute pitch and roll using `atan2f()` on accelerometer components.
- Drive a large centered circular bubble infographic (`rbgfx`) directly from `ax/ay`.
- Observe why simple gravity-based tilt breaks down during linear acceleration or shaking.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board (6-axis IMU).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   acc, gyro   ┌───────────────┐   bx, by, deg   ┌──────────────┐
│  QMI8658     │ ────────────► │  LPF & atan2  │ ──────────────► │   PSRAM FB   │
│  6-Axis IMU  │               │ (Pitch/Roll)  │                 │  (Bullseye)  │
└──────────────┘               └───────────────┘                 └──────┬───────┘
                                                                        │ flush
                                                                        ▼
                                                                 ┌──────────────┐
                                                                 │  ST7789 LCD  │
                                                                 │  (40 Hz)     │
                                                                 └──────────────┘
```

### Sequence Diagram

```
app_main         QMI8658 IMU        LPF / atan2       PSRAM FB       ST7789 LCD
   |                  |                  |                |              |
   |-- bsp_imu_read ->|                  |                |              |
   |<- acc, gyro -----|                  |                |              |
   |-- filter + tilt ------------------->|                |              |
   |<- bx, by, pitch, roll --------------|                |              |
   |-- draw bullseye + bubble --------------------------->|              |
   |-- rbgfx_flush() --------------------------------------------------->|
   |-- vTaskDelay(25 ms)                 |                |              |
```

## 6. Source Code Walkthrough

- `main/main.c` reads IMU accelerometer/gyro values with a 25 ms loop delay (nominally up to 40 Hz), renders a large circular bullseye spirit-level bubble (`rbgfx`) in the center, and displays muted `ACC` / `GYRO` (X/Y/Z) and `Pitch` / `Roll` readouts around it.

## 7. SDK API Explanation

- `bsp_imu_read()`: Reads acceleration and angular velocity. The application filters acceleration, computes angles with `atan2f()`, clamps the bubble displacement and draws it using `rbgfx`.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/10-spirit-level/` (not the repository root).
2. This project defaults automatically to **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\10-spirit-level
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/10-spirit-level
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Tilting the board smoothly moves the bubble toward the raised side and updates Pitch/Roll degrees. Shaking horizontally makes the bubble jump even when the board stays flat.

## 10. Runtime Experiments (No Source Edits)

- Hold the board flat and slide it briskly left/right: observe false tilt angles caused by linear acceleration (`a_linear + g`).

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/10-spirit-level/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
