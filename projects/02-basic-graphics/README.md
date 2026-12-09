# 02 — Basic Graphics

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Demonstrate RGB565 color encoding and 2D drawing primitives on the PSRAM framebuffer.

## 2. Learning Objectives

- Understand 320x240 landscape coordinates (origin top-left).
- Encode 16-bit RGB565 colors using `RBGFX_RGB(r, g, b)`.
- Draw grids, rectangles, rounded rectangles, circles, thick lines, and annular arcs.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board.

## 5. Architecture Diagram

```text
bsp_fb_alloc() -> rbgfx_fill() -> rbgfx_hline/vline/fill_rect/fill_round_rect/fill_circle/line/fill_arc -> rbgfx_flush()
```

## 6. Source Code Walkthrough

- `main/main.c` clears the framebuffer, draws a 40 px reference grid, renders a header banner, and draws labeled geometric primitives across the screen before flushing once.

## 7. SDK API Explanation

- `RBGFX_RGB(r,g,b)`: Packs 8-bit R/G/B channels into 16-bit RGB565.
- `rbgfx_fill_arc()`: Draws an annular sector used as the foundation for gauges and dials.
- `rbgfx_line()`: Draws arbitrary-angle lines with configurable pixel thickness.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/02-basic-graphics/` (not the repository root).
2. Select **`ws28p`** or **`es3c28p`** using the **ESP-IDF: Select Project Configuration** command in VS Code.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** (or run `idf.py build`).
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

## 9. Expected Hardware Behavior

LCD displays a crisp 40 px coordinate grid with a red rectangle, green rounded rectangle, cyan circle, crossed thick lines, and an orange annular arc.

## 10. Runtime Experiments (No Source Edits)

- Inspect pixel alignment against the 40 px background grid.
- Compare visual anti-aliasing/thickness between the 4 px yellow line and 2 px magenta line.

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/02-basic-graphics/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
