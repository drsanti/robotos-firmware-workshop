# Independent three-hour Firmware & Edge AI workshop
Audience: C/embedded developers, no other workshop prerequisite. ESP-IDF project and binary SDK (.a + headers) only, not core source. Instructor prepares both board tracks, versioned SDK/toolchain, rbdev, model packages and tested reference firmware/recovery. Preflight before class: doctor, dependencies, port/board, build/flash smoke; no training required. Use Windows/macOS/Linux instructions only where verified.

| Minutes | Lab | Outcome |
|---|---|---|
| 0–10 | Architecture | SDK vs user application, traditional rules vs inference |
| 10–30 | Hello firmware | Edit C, build/link/flash |
| 30–55 | LCD/touch | Widget and event callback |
| 55–80 | Sensor/FreeRTOS | Real sample data, timestamp, task/queue |
| 80–90 | Break | |
| 90–120 | On-device inference | Load approved int8 model, display class/score, compare rules; explain profile/window/hop |
| 120–145 | AI callbacks | Register arbitrary classes, implement actions; threshold and rearm/state changes |
| 145–160 | Connected firmware | Typed AI event via bridge/host, optional if hardware unavailable with honest limitation |
| 160–180 | Capstone | Custom gesture/keyword actions, offline demonstration |

WS28P motion: shake/rotate/tilt with background model, additionally demonstrate two-class no-background and mixed activity model behavior; idle can be activity. ES3C28P speech: tested keyword model; map start/stop/next to harmless LCD/sound/RGB actions. Different sensors, same SDK programming model. Provide starter skeleton, TODOs, step-by-step lab, solutions, tested defaults, API quick ref, instructor timings, expected outputs and troubleshooting. Students do not need to implement drivers/TFLM or train models. Instructor may demo Studio collect/train/evaluate/export; optional after class. Do not control real dangerous machinery via raw classifier callbacks.

Examples: hello, interactive LCD/touch, sensor dashboard, low-level model infer, class callbacks, speech callbacks, AI UI/action, typed publication, custom model load, advanced tasks/diagnostics. Reuse existing demos/device labs. Full-stack and robotics cohorts receive pre-flashed validated reference firmware and/or simulator independently, not student outputs. No private core distribution; no hidden private dependencies.
