# 00 — Getting Started (Live Coding Firmware & FreeRTOS)

**Interactive Lab Sheet:** [LABSHEET.md (Step-by-Step Thai Live Coding Guide)](LABSHEET.md) · **Slide Deck:** [SLIDES-CONTENT.md](SLIDES-CONTENT.md) / [00-getting-started-slides.json](00-getting-started-slides.json)

## 1. Project Overview

A beginner-friendly, 7-step live-coding firmware project designed for teaching ESP-IDF, FreeRTOS, sensor reading, actuator control, and event-driven callbacks line by line. All graphics complexity is isolated inside [`main/ui_plain.c`](main/ui_plain.c) (`ui_init()`, `ui_clear()`, `ui_print()`), leaving [`main/main.c`](main/main.c) clean and focused purely on embedded logic.

### Core Concepts & Theory

- **Separation of Concerns (`ui_plain.h`):** Keeping display/framebuffer primitives out of `main.c` lets learners read control flow, sensor sampling, and RTOS primitives without graphics boilerplate.
- **Capability-Driven Initialization (`bsp_caps()`):** Querying hardware capability bitmasks (`BOARD_CAP_IMU`, `BOARD_CAP_BTN`, `BOARD_CAP_LED`) at boot prevents crashes when running the same code across different board SKUs.
- **Non-Blocking RTOS Timing (`vTaskDelay`):** Yielding via `vTaskDelay(pdMS_TO_TICKS(ms))` moves the task to the `Blocked` state so the FreeRTOS scheduler and Idle Task (Watchdog) keep running.
- **Software Debounce (30 ms):** Filtering mechanical switch bounce using `bsp_mono_ns()` (`30,000,000 ns`) and rising-edge detection (`pressed && prev == 0u`).
- **Callback Decoupling (`switch_callback_t`, `on_shake_alert`):** Separating *event detection* from *event action* with function pointers.
- **Thread-Safe Multi-Tasking (`xQueueCreate`, `xQueueSend`, `xQueueReceive`):** Decoupling a high-priority `imu_task` (50 Hz) from `logic_task` using a FIFO FreeRTOS Queue and `portMAX_DELAY` blocking.

## 2. Learning Objectives

- Initialize NVS, BSP, and the 10-line plain text LCD console (`ui_init()` / `ui_print()`).
- Control RGB LEDs (`bsp_led_rgb()`) with FreeRTOS delays.
- Implement 30 ms software switch debouncing and refactor it into a reusable callback function.
- Sample 6-axis IMU (`bsp_imu_read()`) at 50 Hz, pass structs through a FreeRTOS Queue, and trigger a shake-alert callback with cooldown.

## 3. Supported Boards

- Primary: **`ws28p`** (Switch + 6-Axis IMU + RGB LED + 320×240 LCD)
- Compatible (Steps 1–4): `es3c28p` (Steps 5–7 display a friendly notice if `BOARD_CAP_IMU` is absent)

## 4. Architecture Diagram

### Block Diagram

```
┌──────────────┐   bsp_buttons()   ┌───────────────────┐   ui_print()   ┌──────────────────┐
│  Switch &    │ ────────────────► │     main.c        │ ─────────────► │   ui_plain.c     │
│  QMI8658 IMU │   bsp_imu_read()  │ (Tasks, Queue &   │                │ (10-Line Console)│
└──────────────┘                   │  Callbacks)       │                └────────┬─────────┘
                                   └─────────┬─────────┘                         │
                                             │ bsp_led_rgb()                     ▼
                                             ▼                          ┌──────────────────┐
                                   ┌───────────────────┐                │   ST7789 LCD     │
                                   │     RGB LED       │                │   (320 x 240)    │
                                   └───────────────────┘                └──────────────────┘
```

### Sequence Diagram

```
imu_task (Prio 5)      g_imu_q (Queue)      logic_task (Prio 4)     on_shake_alert()     LED & LCD
       |                      |                      |                     |                  |
       |-- bsp_imu_read() --->|                      |                     |                  |
       |-- xQueueSend() ----->|                      |                     |                  |
       |                      |-- xQueueReceive() -->|                     |                  |
       |                      |                      |-- delta > 3.5 ----->|                  |
       |                      |                      |                     |-- bsp_led_rgb -->|
       |                      |                      |                     |-- ui_print() --->|
```

## 5. Build, Flash, and Monitor

### VS Code (ESP-IDF Extension)

1. Open **VS Code** (`File > Open Folder...`) and select `projects/00-getting-started/`.
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** (default).
3. Select your serial port in the ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build**, **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.

### Command Line (Windows PowerShell & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\00-getting-started
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```

**macOS / Linux (bash / zsh — after sourcing `export.sh`):**
```bash
cd projects/00-getting-started
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 6. Expected Behavior

- **Step 1 (default `main.c`):** LCD prints `Step 1: System Ready`, `Board: ws28p`, and `IMU:1 MIC:0 BTN:1 LED:1`.
- **Steps 2–7:** Follow [LABSHEET.md](LABSHEET.md) to copy-paste each step into `main/main.c`, rebuild, and observe LED cycling, debounced button counts, 50 Hz IMU readings, Queue transfers, and red LED shake alerts.

## 7. Troubleshooting

- **Serial port busy:** Close any running ESP-IDF Monitor or RobotOS Studio session before flashing.
- **No IMU on `es3c28p`:** Use `ws28p` for Steps 5–7 (`BOARD_CAP_IMU`).
