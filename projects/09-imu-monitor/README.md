# 09 — IMU Data Monitor

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Acquire 6-axis IMU readings in SI units (`m/s^2` and `rad/s`) at 50 Hz and plot live acceleration.

### Core Concepts & Theory

- **6-Axis MEMS IMU (`QMI8658`):** Measures 3-axis linear acceleration ($m/s^2$, showing $\approx 9.81\text{ m/s}^2$ gravity when stationary) and 3-axis angular velocity ($rad/s$) over I2C.
- **Sampling vs. Display Throttling:** Sampling at 50 Hz (`20 ms`) captures motion accurately while updating LCD text at 10 Hz (`100 ms`) keeps numbers readable and saves SPI bandwidth.
- **Accurate Text Bounding:** Aligning fixed-width numeric fields (`%+5.2f`) prevents jitter and overlapping text on the 320×240 screen.

## 2. Learning Objectives

- Verify `BOARD_CAP_IMU` before accessing IMU APIs.
- Read 3-axis accelerometer (`m/s^2`) and 3-axis gyroscope (`rad/s`) via `bsp_imu_read()`.
- Plot 3 channels simultaneously on `rb_chart_t`.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board (6-axis QMI8658 IMU).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   50 Hz SI    ┌───────────────┐   acc[3]        ┌──────────────┐
│  QMI8658     │ ────────────► │   app_main    │ ──────────────► │  rb_chart_t  │
│  6-Axis IMU  │               │ (20 ms loop)  │                 │ (ax, ay, az) │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ every 500 ms                   │ flush
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │ Serial Monitor│                 │  ST7789 LCD  │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
app_main         QMI8658 IMU        rb_chart_t       ST7789 LCD      Serial
   |                  |                 |                |             |
   |-- bsp_imu_read ->|                 |                |             |
   |<- acc[3],gyro[3]-|                 |                |             |
   |-- push_frame(acc) ---------------->|                |             |
   |-- every 100 ms: update labels --------------------->|             |
   |-- rb_display_flush() ------------------------------>|             |
   |-- every 500 ms: printf("IMU ...") ------------------------------->|
   |-- vTaskDelay(20 ms)                |                |             |
```

## 6. Source Code Walkthrough

- `main/main.c` reads `bsp_imu_read()` every 20 ms (50 Hz), pushes `[ax, ay, az]` to a 3-channel history chart (`-20..+20 m/s^2`), and refreshes numeric `m/s^2` and `rad/s` labels.

## 7. SDK API Explanation

- `bsp_imu_read(acc, gyro)`: Reads calibrated 6-axis SI units: `accel_mps2[3]` and `gyro_rads[3]`.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/09-imu-monitor/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\09-imu-monitor
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/09-imu-monitor
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Resting flat shows ~`9.81 m/s^2` on Z and ~`0 rad/s` on gyro. Tilting or rotating the board moves the 3 plotted curves in real time.

## 10. Runtime Experiments (No Source Edits)

- Place the board flat, then rotate 90 degrees onto each edge to see `+9.81` / `-9.81 m/s^2` shift between X, Y, and Z.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/09-imu-monitor/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
