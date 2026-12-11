# 02 — Basic Graphics

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Demonstrate RGB565 color encoding and 2D drawing primitives on the PSRAM framebuffer.

### Core Concepts & Theory

- **RGB565 Color Packing:** Each pixel is packed into 16 bits (5 red, 6 green, 5 blue) to halve SPI transfer bandwidth and RAM usage compared to 24-bit RGB888.
- **2D Rasterization in Framebuffer:** Lines, rectangles, circles, and text are rasterized into PSRAM first; `rbgfx_flush()` pushes the composed frame atomically to the ST7789 LCD.
- **Coordinate Bounds:** Clamping primitives inside `[0..319, 0..239]` prevents buffer overruns in PSRAM.

## 2. Learning Objectives

- Understand 320x240 landscape coordinates (origin top-left).
- Encode 16-bit RGB565 colors using `RBGFX_RGB(r, g, b)`.
- Draw grids, rectangles, rounded rectangles, circles, thick lines, and annular arcs.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   init LCD    ┌───────────────┐   primitives    ┌──────────────┐
│  NVS & BSP   │ ────────────► │   app_main    │ ──────────────► │   PSRAM FB   │
│ (bsp_init()) │               │ (rbgfx_* API) │                 │  (RGB565)    │
└──────────────┘               └───────────────┘                 └──────┬───────┘
                                                                        │ flush
                                                                        ▼
                                                                 ┌──────────────┐
                                                                 │  ST7789 LCD  │
                                                                 │  (320x240)   │
                                                                 └──────────────┘
```

### Sequence Diagram

```
app_main        PSRAM FB         ST7789 LCD         BSP
   |                |                |               |
   |-- bsp_init() ---------------------------------->|
   |-- alloc FB --->|                |               |
   |-- fill(bg) --->|                |               |
   |-- shapes/arc ->|                |               |
   |-- rbgfx_flush() --------------->|               |
   |-- printf()     |                |               |
```

## 6. Source Code Walkthrough

- `main/main.c` clears the framebuffer, draws a 40 px reference grid, renders a header banner, and draws labeled geometric primitives across the screen before flushing once.

## 7. SDK API Explanation

- `RBGFX_RGB(r,g,b)`: Packs 8-bit R/G/B channels into 16-bit RGB565.
- `rbgfx_fill_arc()`: Draws an annular sector used as the foundation for gauges and dials.
- `rbgfx_line()`: Draws arbitrary-angle lines with configurable pixel thickness.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/02-basic-graphics/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\02-basic-graphics
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/02-basic-graphics
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

LCD displays a crisp 40 px coordinate grid with a red rectangle, green rounded rectangle, cyan circle, crossed thick lines, and an orange annular arc.

## 10. Runtime Experiments (No Source Edits)

- Inspect pixel alignment against the 40 px background grid.
- Compare visual anti-aliasing/thickness between the 4 px yellow line and 2 px magenta line.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/02-basic-graphics/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
