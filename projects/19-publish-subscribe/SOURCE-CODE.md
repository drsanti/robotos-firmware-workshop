# 19 — Publish Subscribe: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Exchange binary telemetry and harmless LED commands with a host. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Publish/subscribe decouples producers and consumers, but wire contracts matter.

**Prerequisites:** Basic C and [AI Smart Controller](../18-ai-smart-controller/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Initialize serial transport and node"]
    N1["Register publisher and subscriber"]
    N2["Poll node"]
    N3["Publish telemetry every second"]
    N4["Host command updates state"]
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

Define a packed telemetry structure with magic 0x54425231, uptime_ms, float metric, free_heap and cmd_count. On this target it is 20 bytes; host decoder must agree on little-endian representation and float format.

### 4.2 Data path and processing

Initialize serial transport, node heartbeat 1000 ms, publisher 0x61 and subscriber 0x80. on_host_cmd accepts len ≥ 1, interprets first byte as boolean, increments count and updates optional LED.

### 4.3 Output and coordination

The main loop calls rb_spin_once, uses monotonic ns to schedule one publication per second, reads acceleration z if available and successful, otherwise uses seq % 100 synthetic metric.

### 4.4 Runtime behavior

Publish structure bytes, log and render status. bsp_yield gives other work a chance. Use host_event_monitor.py with the actual serial port and close competing monitors.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
(void)rb_pub_init(&g_node, &g_pub, 0x61u);
(void)rb_sub_init(&g_node, &g_cmd_sub, 0x80u, on_host_cmd, NULL);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_transport_serial_init()` | Set up framed serial transport. |
| `rb_pub_init() / rb_publish()` | Declare message type and publish bytes. |
| `rb_sub_init()` | Bind message type to callback. |
| `rb_spin_once()` | Cooperatively process node work. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

COBS framing reserves a delimiter so arbitrary binary bytes can travel as frames. CRC-16/XMODEM detects accidental corruption, not authenticity. A packed struct is a platform-dependent wire contract, unlike a self-describing schema.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

From repository root run python tools/host_event_monitor.py --port YOUR_PORT; optional --toggle-every 3. Compare host telemetry and LCD command counter. WS28P may report az; ES3C28P uses synthetic sequence.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Do not call the synthetic metric a microphone reading. Uptime wraps at 32-bit milliseconds (~49.7 days). Publish returns are ignored; no delivery acknowledgment or authorization is implemented. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why frame a serial byte stream?
2. Why does CRC not authenticate a command?
3. What wire compatibility assumptions does a packed struct make?

## 10. Key takeaway and next steps

Publish/subscribe decouples producers and consumers, but wire contracts matter. Continue to [AI Event Telemetry](../20-ai-event-telemetry/SOURCE-CODE.md) when appropriate for your board.
