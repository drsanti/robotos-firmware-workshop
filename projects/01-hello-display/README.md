# 01 — Hello Display

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Initialize the ROBOTOS BSP, query board capabilities and SDK versions, and render live system status on the LCD.

## 2. Learning Objectives

- Call `bsp_init()` and inspect `bsp_hw_model()` and `bsp_caps()`.
- Query `rb_fw_version()` and `rb_sdk_version()` / `RB_SDK_ABI_VERSION`.
- Allocate a PSRAM RGB565 framebuffer with `bsp_fb_alloc()` and flush text via `rbgfx_flush()`.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board (320x240 LCD, optional RGB LED).

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   caps/ver    ┌───────────────┐   draw RGB565   ┌──────────────┐
│  NVS & BSP   │ ────────────► │   app_main    │ ──────────────► │  ST7789 LCD  │
│ (bsp_init()) │               │ (PSRAM FB +   │                 │  (320x240)   │
└──────┬───────┘               │  1s loop)     │                 └──────────────┘
       │                       └───────┬───────┘
       │ BOARD_CAP_LED                 │ printf()
       ▼                               ▼
┌──────────────┐               ┌───────────────┐
│   RGB LED    │               │ Serial Monitor│
└──────────────┘               └───────────────┘
```

### Sequence Diagram

```
app_main       BSP / NVS        PSRAM FB        ST7789 LCD      RGB LED / Serial
   |               |                |               |                   |
   |-- bsp_init -->|                |               |                   |
   |<- caps/ver ---|                |               |                   |
   |-- alloc FB ------------------->|               |                   |
   |-- draw banner + info --------->|               |                   |
   |-- rbgfx_flush() ------------------------------>|                   |
   |               |                |               |                   |
   |-- bsp_led_rgb(phase) --------------------------------------------->|
   |-- update uptime/heap --------->|               |                   |
   |-- rbgfx_flush() ------------------------------>|                   |
   |-- printf("HELLO ...") -------------------------------------------->|
```

## 6. Source Code Walkthrough

- `main/main.c` initializes NVS and BSP, prints board caps and versions to serial, allocates a 320x240 RGB565 framebuffer, draws the title banner and capability summary, then loops once per second updating uptime, free heap, and cycling the LED.

## 7. SDK API Explanation

- `bsp_init()`: Initializes clocks, GPIO, UART, display, and board peripherals.
- `bsp_caps()`: Returns a bitmask of `BOARD_CAP_*` flags available on the active board.
- `rbgfx_init() / rbgfx_flush()`: Binds a PSRAM RGB565 framebuffer and pushes dirty regions to the LCD.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/01-hello-display/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD shows `Hello ROBOTOS!`, board SKU (`ws28p` or `es3c28p`), firmware/SDK versions, capabilities, and a ticking uptime/heap counter. Serial monitor prints `HELLO board=... uptime=...` every second.

## 10. Runtime Experiments (No Source Edits)

- Compare serial output and LCD `Caps` line between WS28P (`IMU LED BTN`) and ES3C28P (`MIC LED`).
- Observe free heap stability across 60 seconds of periodic display flushes.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/01-hello-display/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
