# Requirements
P0 = initial workshop release; P1 = production extensions; P2 = future extension points. P0 is not safety certification.

| ID | Priority | Requirement |
|---|---|---|
| FW-01 | P0 | Reuse existing core, UI widgets, HAL, transports, TFLM, ESP-NN, IMU/KWS feature extraction, IMU adapter, speech service, parameters and diagnostics. Inspect local work first; no duplicate runtimes. |
| FW-02 | P0 | Modular C API with C++ linkage, optional feature initialization, lifecycle, cleanup, explicit errors and advanced low-level access. Do not force LCD/network/AI to initialize together. |
| FW-03 | P0 | Runtime hardware capabilities; ws28p IMU/RTC, es3c28p microphone/RGB, both LCD/touch/audio/battery. Explicit unsupported errors; simulation only explicit opt-in. Extensible board/provider seams. |
| FW-04 | P0 | Exclusive peripheral owners, timestamped acquisition, bounded buffers, independent consumers, freshness/gap/drop checks. No duplicate sensor tasks or competing drivers. |
| AI-01 | P0 | Real standalone MCU motion and speech inference without PC, Studio or cloud; reuse verified preprocessing and TFLM. |
| AI-02 | P0 | Dynamic 2–16 classifier classes within supported resource limits; user-defined stable IDs and names, arbitrary order, optional zero/one/multiple background classes, explicit roles and policies. No hardcoded gestures or class indices. |
| AI-03 | P0 | Independent per-window results, state transitions, one-shot gesture recognition and no-background policies. Mixed activity/gesture models, opt-in repeat/rearm, confidence gating; see model contract. |
| AI-04 | P0 | Unified motion/speech callback API, generic and class-filtered subscriptions, user context, registration/removal, model identity, generation, sequence, timestamps, scores, latency; bounded dispatch with lifetime and overflow contract. |
| AI-05 | P0 | Application maps events to actions; no AI runtime actuator hardcoding. Never call user callbacks from ISR/capture or inference locks. Deterministic safety/interlocks remain outside recognition. |
| AI-06 | P0 | Embedded approved int8 model package with tensor/profile/class metadata, hashes, version, compatibility, memory validation and rejection before activation. |
| AI-07 | P1 | Validated persistent models, atomic candidate activation/rollback, reboot restore; existing speech RTM2 where applicable, separate compatible IMU provisioning; protect NVS and active model. |
| AI-08 | P1 | Generic custom sensor/model profile extensions; activity, vibration, sound and anomaly support only with explicit input/output/operator contracts. No promise of arbitrary TFLite models. |
| RT-01 | P0 | Bounded steady-state memory/queues/tasks; serialize all ESP-NN tensor access/invoke/model swaps across instances. Slow callbacks must not stall capture/inference. |
| RT-02 | P0 | Handle stale/missing samples, discontinuity, overflow, failures, start/stop, generation changes; suppress obsolete actions, surface diagnostics. |
| UI-01 | P0 | Reuse widgets and actuator APIs; single owner, enqueue work from callbacks. LCD/touch/sound examples, RGB only where supported. |
| MW-01 | P0 | Preserve node/pub/sub/log/parameters/command ACK and existing transport contracts; optional communication, no schema abuse. |
| MW-02 | P0 | Minimal typed AI event publishing demo using existing compatible schema or coordinated canonical extension; host decode tests. |
| MW-03 | P1 | AI status, diagnostics, parameters and provisioning integrations; serial/BLE/network capabilities, existing ownership; host SDK compatibility. |
| DX-01 | P0 | Versioned precompiled static libraries, public headers, IDF components, dependencies, approved models/HAL, docs and examples; clean build without private source. |
| DX-02 | P0 | Single packaging pipeline, archive/header ABI pairing, exact toolchain/dependency lock, artifact checksums, distribution scan and license notices. Replace partial-copy installer. Separate reference firmware images from developer SDK. |
| DX-03 | P0 | Tested defaults, board selection, actionable errors, rbdev/idf.py build/flash workflows; no model training required during workshop. |
| DX-04 | P0 | Independent 180-minute firmware workshop, pretrained models, instructor/student guides, recovery and pre-class setup. |
| QA-01 | P0 | Both-board clean builds, unit and physical tests, offline inference, callback semantics, memory/jitter/latency, 60-minute sustained test, clean public SDK package and honest evidence. |
| QA-02 | P1 | Additional profiles, update failures, integration/load tests and workload-specific production limits. |
| FUT-01 | P2 | New boards, modalities, remote updates and more production use cases as separately scoped work. |

Non-goals: replace ESP-IDF, new graphics/graph engine, Studio runtime requirement, ROS 2 dependency, arbitrary neural networks, safety certification, or full-stack/automation curriculum implementation inside firmware repo. Protect proprietary sources; respect existing license rights and third-party redistribution requirements. Binary distribution does not prevent reverse engineering.
