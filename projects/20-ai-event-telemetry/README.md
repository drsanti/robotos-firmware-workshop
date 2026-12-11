# 20 — AI Event Telemetry

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Stream canonical protobuf AI classification results (`RSP_MSG_ML_EVENT` on `0x2E`) from MCU to a real host subscriber.

### Core Concepts & Theory

- **End-to-End `0x2E MLEV` Protocol:** Packs on-device `ClassificationEvent` (`label`, `confidence`, `model_id`) into compact protobuf telemetry frames.
- **Host Mesh Integration:** `serial-bridge` decodes `0x2E` frames and publishes them to `robotos ui` and Full-Stack Workshop dashboards (Labs 10–12).
- **Observability Without Reflashing:** Inspecting live inference events on the host lets you tune thresholds and action rules rapidly.

## 2. Learning Objectives

- Combine capability-aware on-device AI (`ws28p` IMU or `es3c28p` Speech) with `rb_pub_t`.
- Encode a canonical protobuf envelope with `rb_ai_proto_encode_envelope()` (classification event metadata and timing).
- Decode actual classification results on the host using `tools/host_event_monitor.py`.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P (IMU) or ES3C28P (Mic), host PC with `pyserial`.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   ev          ┌───────────────┐   0x2E Proto    ┌──────────────┐
│ rb_ai_service│ ────────────► │ on_ai_publish │ ──────────────► │   rb_node_t  │
│ (IMU / KWS)  │               │ (Envelope)    │                 │ (COBS+CRC16) │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ state                          │ USB-JTAG
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │  ST7789 LCD   │                 │  Host Tool   │
                               │ (Color Card)  │                 │ (Decoder)    │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
rb_ai_service     on_ai_publish     rb_node_t       Host Tool       ST7789 LCD
      |                 |               |               |               |
      |-- AI result --->|               |               |               |
      |                 |-- encode Envelope             |               |
      |                 |-- rb_publish >|-- 0x2E frame >|               |
      |                 |-- rb_log() -->|-- log frame ->|               |
      |                 |-- update last lbl/score --------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` runs real on-device Motion AI (WS28P) or Speech AI (ES3C28P) and subscribes to AI results, encodes each event into a bounded protobuf buffer, attempts publication on `0x2E`, logs a summary and updates the LCD. The counter records encoded publish attempts, not confirmed host delivery.

## 7. SDK API Explanation

- `rb_ai_proto_encode_envelope()`: Encodes the canonical event envelope.
- `rb_publish(&g_ai_pub, env_buf, (uint16_t)env_len)`: Publishes encoded bytes over framed serial.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/20-ai-event-telemetry/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\20-ai-event-telemetry
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/20-ai-event-telemetry
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD displays a class-colored Hero Event Card (`class (score%)`) plus `PUBLISHED (0x2E)` and `MODALITY` mini cards. Running `python tools/host_event_monitor.py --port COMx` prints `[AI_EVENT] mod=IMU/KWS kind=... class=... score=... infer=...us` alongside `[LOG]` frames.

## 10. Runtime Experiments (No Source Edits)

- Close ESP-IDF monitor, run `python tools/host_event_monitor.py --port COMx`, and shake (WS28P) or speak `red`/`green` (ES3C28P) to observe live decoded AI events on the host.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/20-ai-event-telemetry/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
