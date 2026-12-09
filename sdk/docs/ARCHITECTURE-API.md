# Architecture and API
## Existing baseline
Core archive excludes AI components; reuse robotos_tflm, robotos_imu_features, robotos_imu, robotos_kws_features, robotos_ml and robotos_speech. Speech service currently borrows capture, node and publisher and exposes LED callback/snapshot; decouple recognition from actions and optional communications without duplicating DSP. IMU adapter has host parity/cross-build evidence; physical standalone acceptance is pending in inspected docs. Studio-host Motion is not MCU inference. Check current local state and newer evidence before changes.

## Layers
Application app_main / custom tasks / callbacks -> public feature APIs -> existing component runtimes -> BSP/ESP-IDF/FreeRTOS/TFLM/ESP-NN. Optional modules: system/device, acquisition, AI, event dispatch, UI, actuator, communication, parameters, diagnostics. Keep component-level APIs usable without a mandatory global runtime. Prefer opaque handles for new ABI-sensitive objects, versioned size-tagged config/result structs or an equivalent explicit ABI strategy; C/C++ compatibility. Do not alter public struct layouts silently.

## Ownership and scheduling
One peripheral owner per device. Capture -> timestamped bounded ring/queue -> independent ML, UI, publish consumers. One queue is not broadcast; use snapshots or per-consumer queues. No implicit simulation in production. Dedicated serialized ML owner or global synchronization for all ESP-NN instances, including tensor access and model replacement. Dispatch copies of recognition events to bounded application/event task queues after releasing locks; never in ISR or capture callback. UI/audio/actuator requests go to appropriate owners. Define nonblocking enqueue, queue overflow policy and counters; invalidate obsolete queued events on stop/model generation change. Document allowed callback calls, registration/removal races, in-flight handling, event data lifetime and reentrant stop behavior. Slow handlers must not stall capture/ML; report overflow. Do not force all tasks into all configurations.

Lifecycle: create/configure -> start -> running -> stop -> destroy; handle partial initialization and rollback, idempotence or explicit invalid-state errors, resource cleanup, unsupported device features. If a legacy service cannot restart safely, state limitation and implement safe lifecycle before claiming support.

Illustrative target C API (names not final; harmonize with existing public API):
```c
rb_ai_handle_t *motion;
rb_ai_create(&config, &motion);
rb_ai_load_embedded(motion, &model_package);
rb_ai_on_class(motion, "shake", on_shake, user, &subscription);
rb_ai_on_result(motion, on_result, user, &result_subscription);
rb_ai_start(motion);
// callback: enqueue action; do not block or drive device directly
rb_ai_stop(motion);
rb_ai_unsubscribe(subscription);
rb_ai_destroy(motion);
```
Check every return value in actual examples; model buffers and arena ownership explicit. Class-specific registration uses stable ID or exact name within model identity, not tensor index; absent class returns clear error. Generic callbacks support any compatible classifier without firmware edits. Provide motion/speech convenience wrappers only over same runtime, advanced component-level interfaces for direct scheduling and tensors.

## Real-time and diagnostics
Measure capture rates/jitter, preprocessing/invoke/end-to-end latency (separate window acquisition and event delay), sample/event drops, queue high-water, model/arena bytes, heap/largest block, stack headroom, comm errors and CPU when measurable. Report actual target/toolchain/model/config. Configurable diagnostics, no gratuitous overhead. Bounds based on measured budgets; define limits before acceptance. Handle stale input, overflow, errors, restart, model changes and clean shutdown; no obsolete events. AI only requests actions; deterministic actuator limits, watchdogs and interlocks remain authoritative.
