# 14 — Motion AI Callbacks

## 1. Project Overview

Bind application actions to stable class IDs using `rb_ai_on_class_id()`, `ONE_SHOT` rearm, and state transitions.

## 2. Learning Objectives

- Register class-filtered callbacks by `class_id` (independent of tensor index).
- Compare `RB_AI_POLICY_STATE_TRANSITION` (rotate -> cycle LCD page) vs. `RB_AI_POLICY_ONE_SHOT` (shake -> audio chime).
- Rearm a `ONE_SHOT` gesture explicitly via `rb_ai_rearm()` from a touch button.

## 3. Supported Boards

- WS28P only (`ws28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P board with speaker.

## 5. Architecture Diagram

```text
rb_ai_on_class_id('shake') -> audio_feedback_task (chime)
rb_ai_on_class_id('rotate') -> cycle LCD page
Touch 'Rearm' -> rb_ai_rearm()
```

## 6. Source Code Walkthrough

- `main/main.c` subscribes separately to `shake` (`ONE_SHOT`) and `rotate` (`STATE_TRANSITION`), plays a chime in a dedicated audio task on shake, cycles 3 info pages on rotate, and provides a touch `Rearm One-Shot` button.

## 7. SDK API Explanation

- `rb_ai_on_class_id()`: Subscribes safely to a stable string class ID in the active model generation.
- `rb_ai_rearm()`: Re-arms `RB_AI_POLICY_ONE_SHOT` classes after the application handles a trigger.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/14-motion-ai-callbacks/` (not the repository root).
2. This project defaults automatically to **`ws28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD shows `Page 1/3..3/3`, `Shake` and `Rot` hit counters, and a green `Rearm One-Shot` touch button.

## 10. Runtime Experiments (No Source Edits)

- Tap `Rearm One-Shot` on the touchscreen and observe `ONE_SHOT rearmed via touch button` in serial monitor.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/14-motion-ai-callbacks/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
