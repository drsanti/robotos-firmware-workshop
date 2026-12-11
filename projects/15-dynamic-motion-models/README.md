# 15 — Dynamic Motion Models

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Hot-swap 4 embedded INT8 IMU models (`4c` real trained model by default, plus `2c` no-background, `3c`, and `5c` demonstration models) via touch UI without editing code.

### Core Concepts & Theory

- **Runtime Model Hot-Swapping:** Loading `.tflite` or model artifacts from flash/SPIFFS at runtime lets one firmware run multiple motion classifiers without reflashing.
- **Tensor Arena Lifecycle:** Releasing or reusing the TFLite tensor arena safely prevents heap fragmentation across model switches.
- **Model Metadata Verification:** Checking expected input dimensions and class labels avoids running mismatched sensor pipelines.

## 2. Learning Objectives

- Boot with the real trained 4-class model (`imu-gesture-4c`: `idle, shake, circle, lift`) and hot-swap between 2 (`rotate, shake`), 3 (`idle, rotate, shake`), and 5 (`idle, rotate, shake, walk, run`) demonstration models dynamically.
- Perform transactional replacement with `rb_ai_load_embedded()` and verify active model preservation when an invalid model fails validation (`Bad`).
- Understand why 2-class no-background softmax cannot reject unknown inputs.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   select idx  ┌───────────────┐   hot-swap      ┌──────────────┐
│  CST3xx      │ ────────────► │  5 UI Buttons │ ──────────────► │ rb_ai_load_  │
│  Touch       │               │(4c/2c/3c/5c/X)│                 │ embedded()   │
└──────────────┘               └───────────────┘                 └──────┬───────┘
                                                                        │ g_arena
                                                                        ▼
┌──────────────┐   50 Hz IMU   ┌───────────────┐   inference     ┌──────────────┐
│  QMI8658     │ ────────────► │ rb_ai_feed_   │ ──────────────► │  ST7789 LCD  │
│  6-Axis IMU  │               │ imu()         │                 │  (Result)    │
└──────────────┘               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
Touch / UI       app_main       rb_ai_load_embedded      QMI8658 IMU      ST7789 LCD
    |               |                    |                    |               |
    |-- tap 3c ---->|                    |                    |               |
    |               |-- build_package -->|                    |               |
    |               |-- verify + swap -->|                    |               |
    |               |<- ESP_OK (or err)--|                    |               |
    |               |-- every 20 ms: bsp_imu_read() --------->|               |
    |               |-- rb_ai_feed_imu() |                    |               |
    |               |-- update model + result labels ------------------------>|
```

## 6. Source Code Walkthrough

- `main/main.c` embeds 4 models in flash (`4c` real trained model from `trained_imu_model.h`, plus `2c`, `3c`, and `5c` structure-demo models from `imu_demo_models.h`) and provides 5 touch buttons (`4c`, `2c`, `3c`, `5c`, `Bad`).
- Tapping `4c/2c/3c/5c` swaps the active TFLM model live and increments `ev.generation`.
- The inference result label changes color per detected class (`idle`=gray, `shake`=red, `circle`/`rotate`=blue, `lift`/`walk`=green, `run`=yellow/orange).
- Tapping `Bad` feeds garbage bytes and verifies the active model continues uninterrupted.

## 7. SDK API Explanation

- `rb_ai_load_embedded()`: Transactionally validates, allocates, and swaps models without destroying the working model on failure.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/15-dynamic-motion-models/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\15-dynamic-motion-models
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/15-dynamic-motion-models
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

On boot, `4c` (`imu-gesture-4c`) is active so you can test real `idle`, `shake`, `circle`, and `lift` gestures immediately with color-coded result text. Tapping `2c`, `3c`, `5c`, or `4c` updates the active model ID, class list, and generation counter immediately (`2c`/`3c`/`5c` are class-structure demo models). Tapping `Bad` prints `Bad model rejected` while inference keeps running.

## 10. Runtime Experiments (No Source Edits)

- Perform real gestures (`idle`, `shake`, `circle`, `lift`) on `4c`, then tap `2c` -> `5c` -> `Bad` -> `4c` and watch `Gen` increment only on valid swaps.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/15-dynamic-motion-models/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
