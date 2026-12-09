# 12 — FreeRTOS Multitasking

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Demonstrate single-owner hardware tasks communicating through bounded FreeRTOS queues without blocking.

## 2. Learning Objectives

- Assign strict single ownership: `sensor_task` (sensors), `ui_task` (LCD), `audio_task` (speaker).
- Use bounded `xQueueCreate()` and non-blocking `xQueueSend(..., 0)` with drop accounting.
- Prevent slow display or audio writes from stalling 50 Hz sensor acquisition.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board.

## 5. Architecture Diagram

```text
sensor_task --(g_ui_q)--> ui_task (LCD)
sensor_task --(g_audio_q)--> audio_task (Speaker)
```

## 6. Source Code Walkthrough

- `main/main.c` spawns three FreeRTOS tasks with separate stacks and priorities. `sensor_task` adapts to `BOARD_CAP_IMU` or `BOARD_CAP_MIC`, feeds `g_ui_q`, and posts an alert ping to `g_audio_q` on threshold crossings.

## 7. SDK API Explanation

- `xQueueCreate() / xQueueSend(..., 0)`: Bounded producer-consumer communication with explicit overflow counting.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/12-freertos-multitasking/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD plots the live sensor metric while `Drops:0` stays steady; shaking (WS28P) or clapping (ES3C28P) triggers an `ALERT` chime without freezing the UI.

## 10. Runtime Experiments (No Source Edits)

- Trigger repeated alerts to verify the UI chart continues scrolling smoothly during audio playback.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/12-freertos-multitasking/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
