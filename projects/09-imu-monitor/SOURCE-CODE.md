# 09 — IMU Monitor: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Acquire real six-axis sensor measurements and plot three acceleration channels. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Six-axis measurement is the foundation of motion processing.

**Prerequisites:** Basic C and [Dashboard](../08-dashboard/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Build chart and labels"]
    N1["Check IMU capability"]
    N2["Read accelerometer and gyro"]
    N3["Append acceleration frame"]
    N4["Update labels and log"]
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

The static 180 × 3 float buffer supports 180 three-channel frames. Chart range is −20 to +20 m/s².

### 4.2 Data path and processing

After screen setup, the code checks BOARD_CAP_IMU and displays an error and returns on unsupported hardware.

### 4.3 Output and coordination

bsp_imu_read fills acceleration and angular velocity arrays; only successful reads are plotted. Every fifth iteration updates labels and every 25th logs six values.

### 4.4 Runtime behavior

The 20 ms relative delay gives a nominal 50 Hz loop, not guaranteed 50 Hz sampling. Display flush runs on every iteration.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if (bsp_imu_read(acc, gyro) == 0) {
    rb_chart_push_frame(&chart, acc, 3);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_imu_read(acc,gyro)` | Read three acceleration and three angular velocity values in SI units. |
| `rb_chart_set_channels()` | Choose three plotted channels. |
| `rb_chart_push_frame()` | Submit one vector. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

Acceleration is in m/s² and angular velocity in rad/s. At rest the accelerometer norm is approximately 9.81 m/s² and gyro ideally near zero. 180 × 3 × 4 = 2160 bytes; nominal history is 3.6 s.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Place the board still, rotate slowly, then hold at a different orientation. Compare acceleration norm and gyro values; identify why the gyro is not an angle.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Sensor errors skip data rather than inventing measurements. Labels are decimated and display range can saturate; axes and calibration depend on board orientation. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why does a stationary accelerometer read gravity?
2. Why is gyro not orientation?
3. How does rendering affect sampling timing?

## 10. Key takeaway and next steps

Six-axis measurement is the foundation of motion processing. Continue to [Spirit Level](../10-spirit-level/SOURCE-CODE.md) when appropriate for your board.
