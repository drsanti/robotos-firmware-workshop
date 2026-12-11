# 13 — Motion AI Inference

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Run on-device 50 Hz IMU preprocessing and quantized INT8 TFLite Micro + ESP-NN classification.

### Core Concepts & Theory

- **Sliding-Window Feature Buffer:** Edge TinyML models require a fixed time window (e.g., 50–100 IMU samples) normalized to match training scale.
- **Quantized `int8` Inference:** Running quantized neural networks on ESP32-S3 vector/DSP instructions achieves millisecond inference latency in kilobytes of RAM.
- **Softmax Confidence:** Outputs probability scores per motion class; thresholding rejects uncertain transitions.

## 2. Learning Objectives

- Explain the AI service acquisition and windowing pipeline (fallback model: 50 Hz, 100 samples, 200 ms hop).
- Create `rb_ai_service_t`, load the persisted model or use the trained embedded fallback (`trained_imu_model.h`).
- Inspect up to four class score bars and preprocess/inference microsecond timings.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   50 Hz IMU   ┌───────────────┐   g_last_ev     ┌──────────────┐
│ rb_ai_service│ ────────────► │ TFLite Micro  │ ──────────────► │ on_motion_   │
│ (Ring + Win) │               │ + ESP-NN INT8 │                 │ result()     │
└──────────────┘               └───────────────┘                 └──────┬───────┘
                                                                        │ 250 ms
                                                                        ▼
                                                                 ┌──────────────┐
                                                                 │  ST7789 LCD  │
                                                                 │ (Score Bars) │
                                                                 └──────────────┘
```

### Sequence Diagram

```
QMI8658 IMU     rb_ai_service     TFLM + ESP-NN     on_motion_result   LCD / Serial
     |                |                 |                   |               |
     |-- 50 Hz IMU -->|                 |                   |               |
     |                |-- 100-sample -->|                   |               |
     |                |                 |-- invoke INT8     |               |
     |                |                 |-- ev (scores) --->|               |
     |                |                 |                   |-- printf() -->|
     |                |                 |                   |-- g_has_ev=1  |
     |                |                 |                   |-- 250msflush >|
```

## 6. Source Code Walkthrough

- `main/main.c` configures the trained `imu-gesture-4c` fallback (`idle`, `shake`, `circle`, `lift`), attempts to load `tflm_models`, subscribes to results, starts the service and displays the active model's scores and latency.

## 7. SDK API Explanation

- `rb_ai_service_create()` / `rb_ai_service_load_partition()` / `rb_ai_service_start()`: Configure, load and run the AI service.
- `rb_ai_on_result()` / `rb_ai_get_active_package()`: Observe classification results and active model metadata.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/13-motion-ai-inference/` (not the repository root).
2. This project defaults automatically to **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\13-motion-ai-inference
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/13-motion-ai-inference
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD shows `Class`, confidence percentage, `Pre` / `Inf` latency (us), and up to four live score bars; serial prints `MOTION_INF class=...` every hop.

## 10. Runtime Experiments (No Source Edits)

- Inspect the active model ID in the serial log. If the trained 4-class fallback is active, compare idle, shake, circle and lift. Record actual scores and latency rather than assuming accuracy.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/13-motion-ai-inference/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
