# 03 — Button Input: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Turn raw button levels and touch contact into discrete press/release events. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Stable levels and edge events are different representations of input.

**Prerequisites:** Basic C and [Basic Graphics](../02-basic-graphics/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Poll hardware and touch"]
    N1["Track raw stability"]
    N2["Detect changed bits"]
    N3["Update counts and LED"]
    N4["Redraw on dirty flag"]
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

Check BOARD_CAP_BTN and read the hardware mask only when present. raw_prev, debounced and last_change_ns track distinct states.

### 4.2 Data path and processing

Touch is read on both boards and any first non-UP contact is treated as a press; the implementation does not test a bottom-zone coordinate despite its comment. touch_prev prevents repeat counts while held.

### 4.3 Output and coordination

When the raw mask changes, reset the timestamp. After at least 30 ms of unchanged raw state, compare against the debounced mask. New set bits mean press, cleared bits mean release; each counter increments once per detected mask transition of that type.

### 4.4 Runtime behavior

LED reflects either debounced hardware state or touch state. dirty avoids redrawing on unchanged inputs. Poll delay is 10 ms plus loop work.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if ((debounced & ~prev) != 0u) {
    press_count++;
}
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_buttons()` | Read the current button mask. |
| `bsp_mono_ns()` | Monotonic timestamp in nanoseconds. |
| `bsp_touch_read(&ts)` | Return a touch sample with contact count and events. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

30,000,000 ns = 30 ms. For old mask P and new mask N, rising bits = N & ~P, falling bits = P & ~N. Debouncing is temporal filtering, not simply delaying after each button press.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Hold a button, release it, then tap the screen. Compare BTN and TOUCH_BTN logs and check counters. On a board with no physical button, use touch.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

The touch path has no separate 30 ms debounce; a failed read can be interpreted as release. Simultaneous changed bits count as one mask event, not one event per button. Polling can miss short pulses. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why are raw_prev and debounced separate?
2. What happens if the mask changes during the stability window?
3. Why is a held button not counted every loop?

## 10. Key takeaway and next steps

Stable levels and edge events are different representations of input. Continue to [Audio Generator](../04-audio-generator/SOURCE-CODE.md) when appropriate for your board.
