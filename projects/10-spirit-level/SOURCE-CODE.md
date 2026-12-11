# 10 — Spirit Level: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Estimate static tilt with gravity and map acceleration to a visual bubble. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Conventional physics-based estimation has explicit assumptions and limitations.

**Prerequisites:** Basic C and [IMU Monitor](../09-imu-monitor/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Check IMU"]
    N1["Read six axes"]
    N2["Filter ax and ay"]
    N3["Compute pitch and roll"]
    N4["Clamp and render bubble"]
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

Initialize raw framebuffer, set center and radii, and return with an error if IMU absent.

### 4.2 Data path and processing

Filter ax and ay by 0.7 previous + 0.3 current. The displayed pitch and roll are calculated from raw acceleration, not the filtered values or gyro.

### 4.3 Output and coordination

Map filtered ax to −14 pixels per m/s² and ay to +14. Compute vector length and scale both components when exceeding maximum radius 65 pixels.

### 4.4 Runtime behavior

Choose bubble color based on distance (10 and 38 pixels), draw rings and readouts. Gyro is displayed only; loop delays 25 ms.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
float roll_deg  = atan2f(acc[1], acc[2]) * 57.29578f;
float pitch_deg = atan2f(-acc[0], sqrtf(acc[1] * acc[1] + acc[2] * acc[2])) * 57.29578f;
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_imu_read()` | Read sensor vector. |
| `rbgfx_fill_arc()` | Draw concentric visual rings. |
| `rbgfx_fill_circle()` | Draw the bubble. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

Roll = atan2(ay,az); pitch = atan2(−ax, sqrt(ay²+az²)); convert rad to degrees by 180/π. Low-pass y[k]=0.7y[k−1]+0.3x[k]. This is gravity-based tilt, not sensor fusion.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Place flat, tilt gently, then move the board without changing orientation. Observe how transient acceleration disturbs the bubble. Compare raw angle readouts and filtered motion.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Accelerometers cannot separate gravity and linear acceleration from one sample. Yaw is not estimated. This implementation uses raw rbgfx, not rb_level_t, despite the header comment; it is not a calibrated measuring instrument. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why does linear acceleration cause false tilt?
2. Why clamp a vector instead of each coordinate?
3. Why is yaw missing?

## 10. Key takeaway and next steps

Conventional physics-based estimation has explicit assumptions and limitations. Continue to [Microphone Monitor](../11-microphone-monitor/SOURCE-CODE.md) when appropriate for your board.
