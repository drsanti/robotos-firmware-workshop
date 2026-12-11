# 19 — ROBOTOS Publish & Subscribe

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Run a real ROBOTOS middleware node with typed telemetry publication and host command subscription.

### Core Concepts & Theory

- **USB Serial Transport (`COBS` + Protobuf):** Consistent Overhead Byte Stuffing (`COBS`) frames binary Protobuf packets cleanly over UART/USB-CDC.
- **Pub/Sub Decoupling:** Firmware publishes typed telemetry (`BoardInfo`, `Imu`, `AudioLevel`, `BatteryStatus`) without knowing whether `robotos ui` or a Next.js app is listening.
- **Bridge Architecture:** Host `serial-bridge` bridges USB serial frames onto the local ROBOTOS mesh (`:7447`).

## 2. Learning Objectives

- Initialize `rb_transport_serial_t` and `rb_node_t` with COBS + CRC-16/XMODEM framing.
- Publish periodic binary telemetry packets (`msg_type 0x61`) and framed logs (`rb_log`).
- Subscribe to host commands (`msg_type 0x80`) via `rb_sub_t` to toggle the board LED.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board, host PC with `pyserial`.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   topic 0x61  ┌───────────────┐   COBS+CRC16    ┌──────────────┐
│  rb_pub_t    │ ────────────► │   rb_node_t   │ ──────────────► │  Host Tool   │
│ (Telemetry)  │               │ (rb_spin_once)│                 │ (Python/USB) │
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       ▲                                │
                                       │ 0x80 CMD                       │ 0x80 CMD
                                       │                                ▼
┌──────────────┐   on_host_cmd ┌───────┴───────┐                 ┌──────────────┐
│ LCD & RGB LED│ ◄──────────── │   rb_sub_t    │ ◄────────────── │  USB-JTAG    │
└──────────────┘               │  (LED Cmd)    │                 │  RX Frame    │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
app_main         rb_node_t        Host Tool       LCD & RGB LED
   |                 |                |                 |
   |-- 1s: publish ->|-- 0x61 COBS -->|                 |
   |-- rb_log() ---->|-- log frame -->|                 |
   |                 |<- 0x80 LED ON -|                 |
   |-- spin_once() ->|                |                 |
   |<- on_host_cmd --|                |                 |
   |-- bsp_led_rgb() + draw RX card ------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` initializes `rb_node_t`, publishes a 20-byte `workshop_telemetry_t` packet + `rb_log` every 1 s, and handles incoming `0x80` bytes in `on_host_cmd()` while calling `rb_spin_once(&g_node)`.

## 7. SDK API Explanation

- `rb_node_init() / rb_pub_init() / rb_sub_init()`: Sets up typed binary pub/sub topics over COBS serial.
- `rb_publish() / rb_log() / rb_spin_once()`: Emits framed packets/logs and dispatches incoming commands.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/19-publish-subscribe/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\19-publish-subscribe
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/19-publish-subscribe
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD shows a 2-card infographic: `TX Telemetry (0x61)` with live `seq` / `Metric`, and `RX CMD: LED OFF / LED ON` (turns green when LED is ON). Running `python tools/host_event_monitor.py --port COMx --toggle-every 2` prints decoded telemetry and toggles the RX card.

## 10. Runtime Experiments (No Source Edits)

- Run `python tools/host_event_monitor.py --port COMx --toggle-every 3` (close VS Code serial monitor first) and watch `Host cmds` increment every 3 seconds.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/19-publish-subscribe/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
