# 06 — Touch Input: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Transform raw capacitive contact data into a persistent drawn trail. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. A touch UI is an interpretation of sampled position and contact state.

**Prerequisites:** Basic C and [Sound and Music](../05-sound-and-music/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Read touch sample"]
    N1["Determine DOWN or UP"]
    N2["Draw in canvas region"]
    N3["Update previous point"]
    N4["Flush changes"]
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

Initialize a raw graphics framebuffer and draw header and instruction line. prev_x and prev_y start at -1, while was_down tracks the logical contact state.

### 4.2 Data path and processing

event_name maps event 0 to DOWN, 1 to UP, otherwise CONTACT. Only pts[0] is used for the trail even when the contact count is greater than one.

### 4.3 Output and coordination

Draw only when y > 68. If a prior valid canvas point exists draw a line to it; otherwise place a circle. Update the header with current coordinates and log the first DOWN.

### 4.4 Runtime behavior

On release reset previous coordinates, update status and flush. Existing trail pixels remain in the framebuffer. Poll delay is 15 ms.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
int down = (smp.n > 0 && smp.pts[0].event != 1);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_touch_read(&smp)` | Fetch contact count, coordinates and event values. |
| `rbgfx_line()` | Connect successive points. |
| `rbgfx_fill_circle()` | Mark initial contact. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

Sampled touch creates discrete points, not a continuous path; drawing lines interpolates between readings. The previous point is state stored across loop iterations.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Draw slowly, then quickly; lift and begin another stroke. Compare coordinates near the screen edges and observe touch logs.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Only the first contact is tracked; contact identity and multi-touch gestures are not implemented. Moving above the drawing region does not reset the previous valid point, so re-entry can connect across the gap. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why reset the previous point on release?
2. What does smp.n represent?
3. How does polling rate affect drawing?

## 10. Key takeaway and next steps

A touch UI is an interpretation of sampled position and contact state. Continue to [UI Widgets](../07-ui-widgets/SOURCE-CODE.md) when appropriate for your board.
