# 16 — Speech AI Inference

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Run standalone on-device keyword spotting (`rb_speech_init(NULL)`) and visualize full probability vectors.

## 2. Learning Objectives

- Initialize standalone microphone KWS without any host connection (`node = NULL`).
- Query active model identity and class metadata via `rb_speech_get_model_identity()` and `rb_speech_get_class_info()`.
- Forward full `probs_q8` score vectors to `rb_ai_feed_scores()`.

## 3. Supported Boards

- ES3C28P only (`es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, ES3C28P board (onboard microphone).

## 5. Architecture Diagram

```text
bsp_audio_read() -> rb_speech_feed_pcm() -> DS-CNN KWS -> on_speech_scores() -> rb_ai_feed_scores() -> LCD
```

## 6. Source Code Walkthrough

- `main/main.c` initializes `rb_mic_t` + `rb_speech_init(NULL)`, builds `rb_ai_model_package_t` dynamically from `rb_speech_get_class_info()` (active trained 6-class KWS model: `red, green, blue, off, _silence_, _unknown_`), and renders live bars on the LCD.

## 7. SDK API Explanation

- `rb_speech_init() / rb_speech_feed_pcm() / rb_speech_poll()`: Runs 16 kHz log-mel frontend + DS-CNN KWS locally on MCU.
- `rb_speech_get_class_info()`: Reads class names and background flag from the active embedded speech model.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/16-speech-ai-inference/` (not the repository root).
2. This project defaults automatically to **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD displays `16 Speech AI`, the top recognized keyword, and live percentage bars for every class in the active model.

## 10. Runtime Experiments (No Source Edits)

- Speak `red`, `green`, `blue`, or `off` clearly near the microphone and observe the corresponding score bar jump.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/16-speech-ai-inference/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
