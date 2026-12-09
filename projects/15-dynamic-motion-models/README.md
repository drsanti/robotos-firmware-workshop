# 15 — Dynamic Motion Models

## 1. Project Overview

Hot-swap 2-class (no background), 3-class, and 5-class INT8 models via touch UI without editing code.

## 2. Learning Objectives

- Load models with 2 (`rotate, shake`), 3 (`idle, rotate, shake`), and 5 (`idle, rotate, shake, walk, run`) classes dynamically.
- Perform transactional replacement with `rb_ai_load_embedded()` and verify active model preservation when an invalid model fails validation (`TestBad`).
- Understand why 2-class no-background softmax cannot reject unknown inputs.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board.

## 5. Architecture Diagram

```text
Touch [2c | 3c | 5c | TestBad] -> rb_ai_load_embedded() -> generation++ (or reject & preserve active)
```

## 6. Source Code Walkthrough

- `main/main.c` provides 4 touch buttons (`2c`, `3c`, `5c`, `TestBad`). Tapping `2c/3c/5c` swaps the active TFLM model live and increments `ev.generation`. Tapping `TestBad` feeds garbage bytes and verifies the active model continues uninterrupted.

## 7. SDK API Explanation

- `rb_ai_load_embedded()`: Transactionally validates, allocates, and swaps models without destroying the working model on failure.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/15-dynamic-motion-models/` (not the repository root).
2. This project defaults automatically to **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

Tapping `2c`, `3c`, or `5c` updates the active model ID, class list, and generation counter immediately. Tapping `TestBad` prints `Bad model rejected` while inference keeps running.

## 10. Runtime Experiments (No Source Edits)

- Tap `2c` -> `5c` -> `TestBad` -> `3c` and watch `Gen` increment only on valid swaps.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/15-dynamic-motion-models/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
