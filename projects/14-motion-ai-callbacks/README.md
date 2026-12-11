# 14 — Motion AI Callbacks

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Bind application actions to stable class IDs using `rb_ai_on_class_id()`, `ONE_SHOT` rearm, and state transitions.

### Core Concepts & Theory

- **Event-Driven Inference Decoupling:** Registering an AI callback separates the inference engine from application reactions (LED, LCD, buzzer).
- **Cooldown & Hysteresis:** Requiring minimum confidence and a cooldown window prevents repeated callback firing during a single sustained gesture.
- **Non-Blocking Callback Rule:** Callbacks should update state or post to a queue quickly rather than blocking the inference task.

## 2. Learning Objectives

- Register class-filtered callbacks by `class_id` (independent of tensor index).
- Bind `shake` (`ONE_SHOT` audio chime), `circle` (page/card update), and `lift` (chime) using the real 4-class IMU model (`idle/shake/circle/lift`).
- Rearm a `ONE_SHOT` gesture explicitly via `rb_ai_rearm()` from a touch button.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board with speaker.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   events      ┌───────────────┐   g_beep_req    ┌──────────────┐
│ rb_ai_service│ ────────────► │ class_id CBs  │ ──────────────► │ audio_task   │
│ (ONE_SHOT)   │               │(shake/circle) │                 │ (784 Hz DAC) │
└──────┬───────┘               └───────┬───────┘                 └──────────────┘
       ▲                               │ g_page
       │ rb_ai_rearm()                 ▼
┌──────┴───────┐               ┌───────────────┐
│ CST3xx Touch │               │  ST7789 LCD   │
│ (Rearm Btn)  │               │  (3 Pages)    │
└──────────────┘               └───────────────┘
```

### Sequence Diagram

```
rb_ai_service     on_shake/rotate     audio_task      CST3xx Touch      ST7789 LCD
      |                  |                |                |                |
      |-- shake ev ----->|                |                |                |
      |                  |-- g_beep_req ->|                |                |
      |                  |-- g_page=0 ------------------------------------->|
      |                  |                |-- play 784Hz   |                |
      |                  |                |                |-- tap Rearm -->|
      |<- rb_ai_rearm() -----------------------------------|                |
```

## 6. Source Code Walkthrough

- `main/main.c` subscribes to `shake`, `circle`, and `lift` (`ONE_SHOT`), plays a chime in a dedicated audio task on shake/lift, displays a color-coded Hero Card + 3 mini counter cards (`SHAKE`, `CIRCLE`, `LIFT`), and provides a touch `REARM ONE-SHOT` button.

## 7. SDK API Explanation

- `rb_ai_on_class_id()`: Subscribes safely to a stable string class ID in the active model generation.
- `rb_ai_rearm()`: Re-arms `RB_AI_POLICY_ONE_SHOT` classes after the application handles a trigger.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/14-motion-ai-callbacks/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\14-motion-ai-callbacks
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/14-motion-ai-callbacks
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD shows a color-coded Hero Card (`READY` / `SHAKE!` / `CIRCLE!` / `LIFT!`), 3 counter cards, and a green `REARM ONE-SHOT` touch button.

## 10. Runtime Experiments (No Source Edits)

- Tap `Rearm One-Shot` on the touchscreen and observe `ONE_SHOT rearmed via touch button` in serial monitor.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/14-motion-ai-callbacks/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
