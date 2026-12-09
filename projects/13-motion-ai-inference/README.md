# 13 — Motion AI Inference

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Run on-device 50 Hz IMU preprocessing and quantized INT8 TFLite Micro + ESP-NN classification.

## 2. Learning Objectives

- Acquire 50 Hz IMU samples into `rb_imu_ring_t` (`100`-sample / 2 s window).
- Initialize `rb_ai_t` with a verified `rb_ai_model_package_t` (`imu_demo_models.h`).
- Inspect full class probability bars and preprocess/inference microsecond timings.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board.

## 5. Architecture Diagram

```text
bsp_imu_read() @ 50 Hz -> rb_imu_ring_t -> rb_ai_feed_imu() -> TFLM+ESP-NN -> LCD score bars
```

## 6. Source Code Walkthrough

- `main/main.c` loads the 3-class `imu-demo-3c` INT8 demo package (`idle`, `rotate`, `shake`), snapshots 100-sample windows every 200 ms into `rb_ai_feed_imu()`, and displays winning class + per-class bars + `pre`/`inf` microseconds.

## 7. SDK API Explanation

- `rb_imu_ring_init() / rb_imu_ring_push() / rb_imu_ring_snapshot()`: Manages monotonic timestamped 6-axis sliding windows.
- `rb_ai_create() / rb_ai_load_embedded() / rb_ai_feed_imu()`: Runs TFLite Micro + ESP-NN inference asynchronously.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/13-motion-ai-inference/` (not the repository root).
2. This project defaults automatically to **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD shows `Class`, confidence percentage, `Pre` / `Inf` latency (us), and 3 live score bars; serial prints `MOTION_INF class=...` every hop.

## 10. Runtime Experiments (No Source Edits)

- Note: `imu_demo_models.h` contains deterministic structural demo FlatBuffers to demonstrate the pipeline; see `models/README.md`.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/13-motion-ai-inference/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
