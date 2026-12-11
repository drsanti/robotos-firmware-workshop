# 18 — AI Smart Controller

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Combine capability-aware Edge AI (Motion on WS28P, Speech on ES3C28P) with an Arm/Disarm touch state machine.

### Core Concepts & Theory

- **Closed-Loop Edge AI:** Connects sensor acquisition, on-device AI classification, state machine logic, and physical actuators (LED/LCD/audio) in one RTOS architecture.
- **Deterministic State Transitions:** Combines AI confidence thresholds with manual button overrides for safe physical actuation.
- **Task Isolation:** Keeps sensor/AI tasks independent of slower UI rendering.

## 2. Learning Objectives

- Select AI modality dynamically using `bsp_caps()` (`BOARD_CAP_IMU` vs. `BOARD_CAP_MIC`).
- Gate inference/actuation cleanly with `rb_ai_service_start()` and `rb_ai_service_stop()` via a touch button.
- Observe the intended disarmed action gate; this demo is not a safety interlock.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P (IMU) or ES3C28P (Mic).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   IMU / Mic   ┌───────────────┐   if armed      ┌──────────────┐
│ rb_ai_service│ ────────────► │ action_router │ ──────────────► │ on_ctrl_     │
│ (Cap-Aware)  │               │ (class ->act) │                 │ action()     │
└──────┬───────┘               └───────────────┘                 └──────┬───────┘
       ▲                                                                │ RGB + UI
       │ start / stop                                                   ▼
┌──────┴───────┐                                                 ┌──────────────┐
│ CST3xx Touch │                                                 │  RGB LED &   │
│ (Arm/Disarm) │                                                 │  ST7789 LCD  │
└──────────────┘                                                 └──────────────┘
```

### Sequence Diagram

```
Touch / UI     rb_ai_service     action_router     on_ctrl_action     LCD & LED
    |                |                 |                  |               |
    |-- tap Disarm ->|                 |                  |               |
    |-- stop() ----->|                 |                  |               |
    |-- tap Arm ---->|                 |                  |               |
    |-- start() ---->|                 |                  |               |
    |                |-- AI event ---->|                  |               |
    |                |                 |-- binding ------>|               |
    |                |                 |                  |-- LED + LCD ->|
```

## 6. Source Code Walkthrough

- `main/main.c` configures Motion AI on WS28P or Speech AI on ES3C28P, displays the active modality and `ARMED / DISARMED` state, and lets the user toggle arming via a touch button. The action router binds IMU recognition events or KWS result events to application callbacks.

## 7. SDK API Explanation

- `rb_ai_start() / rb_ai_stop()`: Requests service start/stop; production code must check return values.
- `rb_ai_action_router_set_bindings()`: Validates class-to-action bindings against the active model.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/18-ai-smart-controller/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\18-ai-smart-controller
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/18-ai-smart-controller
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Boot shows a compact `ARMED` badge in the top-right corner, a large color-coded Action Card, and a `DISARM AI` touch button. Tapping `DISARM AI` switches the badge to `DISARM`, stops triggers, and sets the LED dim red; tapping `ARM AI` resumes.

## 10. Runtime Experiments (No Source Edits)

- Disarm the controller, shake or speak a keyword (verify `Triggers` stays frozen), then re-arm and trigger an action.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/18-ai-smart-controller/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
