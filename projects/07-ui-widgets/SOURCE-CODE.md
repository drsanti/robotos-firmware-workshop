# 07 — UI Widgets: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Build a layout tree and synchronize widget state with an optional LED. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Widgets translate input events into application state and outputs.

**Prerequisites:** Basic C and [Touch Input](../06-touch-input/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Build screen and layout"]
    N1["Poll touch"]
    N2["Dispatch widget callbacks"]
    N3["Synchronize state and LED"]
    N4["Flush"]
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

Globals hold a label, switch, slider and button, plus app state: LED on, brightness 40 and click count 0.

### 4.2 Data path and processing

sync_outputs maps brightness 0–100 to 0–128 LED channel values and updates the text label. LED calls are capability-guarded.

### 4.3 Output and coordination

on_switch changes on/off, on_slider changes brightness, and on_button handles CLICK, increments reset count and sets on/50%. Widget setters update the control values as well as app state.

### 4.4 Runtime behavior

app_main builds a row layout with nested two-column row, registers callbacks, reflows, then forwards each successful touch sample to the three interactive controls.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
uint8_t v = g_led_on ? (uint8_t)((g_bright * 128) / 100) : 0;
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_screen_init() / rb_screen_set_root()` | Create a screen and attach its root widget. |
| `rb_layout_add() / rb_screen_reflow()` | Build and arrange child widgets. |
| `rb_switch_set_on_change() / rb_slider_set_on_change()` | Register typed change callbacks. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

State is the source of truth; visual controls and the physical LED represent it. Integer arithmetic truncates the 0–128 mapping. The RESET label means reset settings, not clear the click counter.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Toggle off and move the slider, then toggle on. Press Reset and check brightness, switch and increasing click count. Compare LCD state on boards regardless of LED availability.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Do not assume programmatic setters invoke callbacks; sync_outputs is explicitly called. Percentage is a command level, not calibrated optical brightness. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why centralize synchronization in one function?
2. Why does brightness change while LED is off?
3. What happens when Reset is clicked twice?

## 10. Key takeaway and next steps

Widgets translate input events into application state and outputs. Continue to [Dashboard](../08-dashboard/SOURCE-CODE.md) when appropriate for your board.
