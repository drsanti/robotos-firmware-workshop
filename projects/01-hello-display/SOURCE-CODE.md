# 01 — Hello Display: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Initialize the board, discover peripherals and report runtime status. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. The same app can run on different hardware by consulting capability flags.

**Prerequisites:** Basic C expressions, pointers and the ESP-IDF build/flash workflow.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["NVS and BSP"]
    N1["Capability bitmask and versions"]
    N2["Framebuffer and graphics context"]
    N3["LCD and optional LED"]
    N4["Delay and repeat"]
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

app_main: calls nvs_flash_init (return ignored) and bsp_init before reading hardware identity. The capability bitmask is decoded independently of the board name; rb_fw_version and rb_sdk_version report software versions, while RB_SDK_ABI_VERSION is a compile-time compatibility constant.

### 4.2 Data path and processing

Framebuffer: display dimensions determine allocation size (width × height × 2 bytes). The short-circuit has_gfx expression prevents drawing when display, allocation or graphics initialization fails.

### 4.3 Output and coordination

Initial drawing constructs a header and capability summary. The recurring loop changes LED phase using tick % 3, redraws the status region and logs heap; the display lock surrounds the flush, not every drawing primitive.

### 4.4 Runtime behavior

vTaskDelay(pdMS_TO_TICKS(1000)) yields the task. tick counts loop iterations; the displayed uptime is an approximation, not a hardware timestamp.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
const char *board = bsp_hw_model();
uint32_t caps = bsp_caps();
const char *fw_ver = rb_fw_version();
const char *ai_ver = rb_sdk_version();
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_caps()` | Bitmask of hardware capabilities; use bitwise AND to test individual flags. |
| `bsp_fb_alloc(size)` | Allocates framebuffer storage; check for NULL. |
| `rbgfx_init() / rbgfx_flush()` | Bind graphics context to pixels and transfer the rendered content. |
| `bsp_display_lock() / unlock()` | Protect the display transaction. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

RGB565 uses 16 bits per pixel: 320 × 240 × 2 = 153,600 bytes (150 KiB). The framebuffer is memory, not the LCD itself. A BSP separates application behavior from hardware-specific drivers.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Compare the capability line on both boards, watch HELLO output and note whether free heap stabilizes. Distinguish the physical LED from the simulated heartbeat circle.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

The allocation/init failures leave serial behavior available; the program does not diagnose all NVS failures. Loop counters drift with work time. A production app should check initialization errors. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why is a capability mask preferable to checking board names?
2. How much memory would a 480 × 320 RGB565 buffer require?
3. Why is a delay not an accurate uptime measurement?

## 10. Key takeaway and next steps

The same app can run on different hardware by consulting capability flags. Continue to [Basic Graphics](../02-basic-graphics/SOURCE-CODE.md) when appropriate for your board.
