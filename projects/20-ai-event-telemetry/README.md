# 20 — AI Event Telemetry

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Stream canonical typed AI recognition events (`'RBAE'` on `0x70`) from MCU to a real host subscriber.

## 2. Learning Objectives

- Combine capability-aware on-device AI (`ws28p` IMU or `es3c28p` Speech) with `rb_pub_t`.
- Encode canonical `rb_ai_wire_event_t` packets (`magic='RBAE'`, modality, kind, class, score, `infer_us`).
- Decode actual recognition events on the host using `tools/host_event_monitor.py`.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P (IMU) or ES3C28P (Mic), host PC with `pyserial`.

## 5. Architecture Diagram

```text
On-device AI (IMU/KWS) -> on_ai_publish() -> rb_publish(0x70) + rb_log() -> host_event_monitor.py
```

## 6. Source Code Walkthrough

- `main/main.c` runs real on-device Motion AI (WS28P) or Speech AI (ES3C28P) and publishes every `rb_ai_event_t` on topic `0x70` plus an `rb_log` summary while updating the LCD counter.

## 7. SDK API Explanation

- `rb_publish(&g_ai_pub, &pkt, sizeof(pkt))`: Publishes typed AI event structs over COBS serial.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/20-ai-event-telemetry/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD displays a class-colored Hero Event Card (`class (score%)`) plus `PUBLISHED (0x2E)` and `MODALITY` mini cards. Running `python tools/host_event_monitor.py --port COMx` prints `[AI_EVENT] mod=IMU/KWS kind=... class=... score=... infer=...us` alongside `[LOG]` frames.

## 10. Runtime Experiments (No Source Edits)

- Close ESP-IDF monitor, run `python tools/host_event_monitor.py --port COMx`, and shake (WS28P) or speak `red`/`green` (ES3C28P) to observe live decoded AI events on the host.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/20-ai-event-telemetry/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
