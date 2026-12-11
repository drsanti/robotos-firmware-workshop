# 12 — FreeRTOS Multitasking

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Demonstrate single-owner hardware tasks communicating through bounded FreeRTOS queues without blocking.

### Core Concepts & Theory

- **Preemptive Priority Scheduling:** High-priority sensor tasks preempt lower-priority UI/logging tasks deterministically.
- **Thread-Safe Queues & Mutexes:** Passing structs via `xQueueSend` / `xQueueReceive` eliminates race conditions without global-variable corruption.
- **Watchdog & Idle Task:** Every task must block (`vTaskDelay`, `vTaskDelayUntil`, or `portMAX_DELAY` queue wait) so the Idle Task can feed the Task Watchdog.

## 2. Learning Objectives

- Assign strict single ownership: `sensor_task` (sensors), `ui_task` (LCD), `audio_task` (speaker).
- Use bounded `xQueueCreate()` and non-blocking `xQueueSend(..., 0)` with drop accounting.
- Prevent slow display or audio writes from stalling 50 Hz sensor acquisition.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   g_ui_q (16) ┌───────────────┐   flush         ┌──────────────┐
│ sensor_task  │ ────────────► │   ui_task     │ ──────────────► │  ST7789 LCD  │
│ (IMU / Mic)  │               │ (LCD owner)   │                 │  (Chart)     │
└──────┬───────┘               └───────────────┘                 └──────────────┘
       │ g_audio_q (4)
       ▼
┌──────────────┐   I2S PCM     ┌───────────────┐
│  audio_task  │ ────────────► │  Audio DAC    │
│ (Audio owner)│               │  (660 Hz)     │
└──────────────┘               └───────────────┘
```

### Sequence Diagram

```
sensor_task       g_ui_q          g_audio_q        ui_task        audio_task
     |              |                 |               |               |
     |-- read IMU/Mic                 |               |               |
     |-- send(msg)->|                 |               |               |
     |              |-- receive() ------------------->|               |
     |              |                 |               |-- draw chart  |
     |-- if alert ->|-- send(ping) -->|               |               |
     |              |                 |-- receive() ----------------->|
     |              |                 |               |               |-- beep
```

## 6. Source Code Walkthrough

- `main/main.c` spawns three FreeRTOS tasks with separate stacks and priorities. `sensor_task` adapts to `BOARD_CAP_IMU` or `BOARD_CAP_MIC`, feeds `g_ui_q`, and posts an alert ping to `g_audio_q` on threshold crossings.

## 7. SDK API Explanation

- `xQueueCreate() / xQueueSend(..., 0)`: Bounded producer-consumer communication with explicit overflow counting.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/12-freertos-multitasking/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\12-freertos-multitasking
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/12-freertos-multitasking
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD plots the live sensor metric while `Drops:0` stays steady; shaking (WS28P) or clapping (ES3C28P) triggers an `ALERT` chime without freezing the UI.

## 10. Runtime Experiments (No Source Edits)

- Trigger repeated alerts to verify the UI chart continues scrolling smoothly during audio playback.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/12-freertos-multitasking/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
