# ROBOTOS learning roadmap

This repository is a reusable knowledge base for instructors and learners, not just a bundle of runnable examples. Start with [Getting Started](../GETTING-STARTED.md) and the [instructor guide](INSTRUCTOR-GUIDE.md). Use each project's README to build and flash and its SOURCE-CODE.md to study the implementation. The three-hour workshop uses selected examples; the full catalog supports self-study.

| Level | Project | Board | Core learning objective |
| --- | --- | --- | --- |
| 1 | [Hello Display](../projects/01-hello-display/SOURCE-CODE.md) | Both | Initialize the board, discover peripherals and report runtime status. |
| 1 | [Basic Graphics](../projects/02-basic-graphics/SOURCE-CODE.md) | Both | Build a static graphics scene from drawing primitives. |
| 1 | [Button Input](../projects/03-button-input/SOURCE-CODE.md) | Both | Turn raw button levels and touch contact into discrete press/release events. |
| 1 | [Audio Generator](../projects/04-audio-generator/SOURCE-CODE.md) | Both | Synthesize sampled tones and control playback through touch. |
| 1 | [Sound and Music](../projects/05-sound-and-music/SOURCE-CODE.md) | Both | Compose sound from oscillator and amplitude-envelope stages. |
| 2 | [Touch Input](../projects/06-touch-input/SOURCE-CODE.md) | Both | Transform raw capacitive contact data into a persistent drawn trail. |
| 2 | [UI Widgets](../projects/07-ui-widgets/SOURCE-CODE.md) | Both | Build a layout tree and synchronize widget state with an optional LED. |
| 2 | [Dashboard](../projects/08-dashboard/SOURCE-CODE.md) | Both | Visualize a user-controlled value as an instantaneous gauge and a time series. |
| 3 | [IMU Monitor](../projects/09-imu-monitor/SOURCE-CODE.md) | WS28P | Acquire real six-axis sensor measurements and plot three acceleration channels. |
| 3 | [Spirit Level](../projects/10-spirit-level/SOURCE-CODE.md) | WS28P | Estimate static tilt with gravity and map acceleration to a visual bubble. |
| 3 | [Microphone Monitor](../projects/11-microphone-monitor/SOURCE-CODE.md) | ES3C28P | Compute signal amplitude statistics and visualize microphone PCM. |
| 3 | [FreeRTOS Multitasking](../projects/12-freertos-multitasking/SOURCE-CODE.md) | Both | Separate acquisition, rendering and audio into cooperating FreeRTOS tasks. |
| 4 | [Motion AI Inference](../projects/13-motion-ai-inference/SOURCE-CODE.md) | WS28P | Use the high-level AI service to classify live IMU data. |
| 4 | [Motion AI Callbacks](../projects/14-motion-ai-callbacks/SOURCE-CODE.md) | WS28P | Bind stable gesture IDs to behavior rather than treating every score as a command. |
| 4 | [Dynamic Motion Models](../projects/15-dynamic-motion-models/SOURCE-CODE.md) | WS28P | Explore metadata-driven embedded model replacement and invalid-model handling. |
| 4 | [Speech AI Inference](../projects/16-speech-ai-inference/SOURCE-CODE.md) | ES3C28P | Observe on-device keyword spotting and live microphone level. |
| 4 | [Speech AI Callbacks](../projects/17-speech-ai-callbacks/SOURCE-CODE.md) | ES3C28P | Map recognized command-class keywords to visual and audio actions. |
| 4 | [AI Smart Controller](../projects/18-ai-smart-controller/SOURCE-CODE.md) | Both | Combine AI services, declarative action binding and an arm/disarm state. |
| 5 | [Publish Subscribe](../projects/19-publish-subscribe/SOURCE-CODE.md) | Both | Exchange binary telemetry and harmless LED commands with a host. |
| 5 | [AI Event Telemetry](../projects/20-ai-event-telemetry/SOURCE-CODE.md) | Both | Publish canonical AI classification events from the device to a host. |

## Learning paths

- Common foundation: 01 → 02 → 03 → 04 → 05 → 06 → 07 → 08 → 12.
- WS28P motion: 09 → 10 → 13 → 14 → 15 → 18 → 20.
- ES3C28P speech: 11 → 16 → 17 → 18 → 20.
- Connected firmware: 19 before 20; compare the custom telemetry struct with the canonical protobuf event.

```mermaid
flowchart TD
    F["01–08 Fundamentals and UI"] --> S["09–12 Sensors and RTOS"]
    S --> M["13–15 Motion AI"]
    S --> K["16–17 Speech AI"]
    M --> C["18 Smart controller"]
    K --> C
    C --> T["19–20 Connected firmware"]
```

## How to use the knowledge base

Before running: predict output from source. During running: observe and record evidence. After running: explain the result using APIs, timing, state and constraints. Use the public headers and SDK API as the contract and read [verification status](STATUS.md) for recorded tests, not as a guarantee of every future configuration. Model classes are determined by active metadata; distinguish trained artifacts from structural demos. No manual edits are required during class.
