# 02 — Basic Graphics: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Build a static graphics scene from drawing primitives. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Separate drawing operations from transfer to the physical display.

**Prerequisites:** Basic C and [Hello Display](../01-hello-display/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Initialize display"]
    N1["Allocate RGB565 buffer"]
    N2["Draw grid and shapes"]
    N3["Flush once"]
    N4["Idle"]
    N0 --> N1
    N1 --> N2
    N2 --> N3
    N3 --> N4
```

The diagram is a conceptual reading order; consult the walkthrough for loops, branches and concurrent execution. It is not a timing or scheduling guarantee.

## 3. Project structure and dependencies

- [main/main.c](main/main.c): application entry point and project-specific logic.
- [CMakeLists.txt](CMakeLists.txt) and [main/CMakeLists.txt](main/CMakeLists.txt): ESP-IDF project and component registration with the shared SDK under ../../sdk.
- [sdkconfig.defaults](sdkconfig.defaults): target and default runtime/build settings. Use the existing board preset rather than manually editing these files.
- [Public SDK API](../../sdk/API.md): public interfaces; implementation details of prebuilt archives are outside this walkthrough.

## 4. Source code walkthrough

### 4.1 Initialization and state

After BSP init, check display, buffer and rbgfx_init; return if any fail.

### 4.2 Data path and processing

Read w and h from the display rather than assuming dimensions for the buffer. Vertical and horizontal loops draw a 40-pixel grid from the top-left origin.

### 4.3 Output and coordination

Draw rectangles, rounded rectangles, a circle, two thick diagonal lines and two annular arc layers. The arc layers form a gauge-like visual.

### 4.4 Runtime behavior

Lock, flush and unlock once; subsequent loop only delays, so the scene is not continuously redrawn.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
for (int16_t x = 0; x < (int16_t)w; x += 40) {
    rbgfx_vline(&gfx, x, 0, h, RBGFX_RGB(26, 34, 48));
}
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `RBGFX_RGB(r,g,b)` | Convert color channels to RGB565. |
| `rbgfx_vline() / hline()` | Draw axis-aligned segments. |
| `rbgfx_fill_arc()` | Draw an annular sector using radii and angles. |
| `rbgfx_flush()` | Send changed graphics to the display. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

For conventional RGB565, red and blue have 32 representable levels and green has 64. Conceptually pack (R >> 3) << 11, (G >> 2) << 5 and B >> 3. Pixel coordinates increase rightwards and downwards; color depth is separate from resolution.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Identify the 40-pixel grid, compare line thicknesses and the filled arc against its background. Notice that a static scene stays visible without repeated rendering.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

The layout includes fixed pixel positions suitable for the workshop screen; a different resolution may clip items. The SDK tracks drawing regions internally according to its public graphics interface; do not infer its private rasterizer. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why does green have one extra bit?
2. How does a filled rectangle differ from a line?
3. Why does a static scene need only one flush?

## 10. Key takeaway and next steps

Separate drawing operations from transfer to the physical display. Continue to [Button Input](../03-button-input/SOURCE-CODE.md) when appropriate for your board.
