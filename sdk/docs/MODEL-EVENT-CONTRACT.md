# Dynamic model, class and event contract
## Baseline and required change
At inspected main robotos_imu.h defines RB_IMU_MAX_CLASSES=16; rb_imu_init rejects zero background_mask and all-background masks, validates 2..16 classes, int8 [1,100,6] input and int8 [1,classes] softmax output with scale 1/256, zero point -128. README still says 2–5. rb_imu_infer averages up to 3 score vectors; background re-arms a one-shot hit with 1s cooldown and >=200ms hops. This policy is suitable for some gestures, not universal. Extend/reuse adapter and policy implementation; retain correct legacy behavior where required and correct documentation. No hardcoded class semantics.

## Model capability
P0 supports compatible 2..16 class classifiers with arbitrary class order, stable identifiers and user-defined labels. Class count can differ across models without recompiling runtime. Limits depend on tensor/profile/arena/operator support, not label names. Never truncate or reorder scores silently. Reject out-of-range, duplicate IDs/names, invalid roles/policies, unsupported profiles/operators/shapes/quantization, bad hashes or insufficient memory explicitly. Do not imply all exported Studio models already run on MCU. Additional model types/profiles require separate validation and tests.

Separate:
- tensor_index: output position, contiguous 0..N-1;
- class_id: stable model-scoped identifier (not necessarily index);
- name: stable machine-readable label; optional display label;
- role: background, command, activity, or explicitly defined classification role;
- policy: configured behavior, independently validated and optional app override.
Idle is a class name, not a special token. It may be background for gesture recognition or an activity with enter/exit callbacks for activity monitoring. Background means non-action/rearm according to configured policy; multiple background classes allowed. Zero backgrounds valid for continuous and explicit no-background policies. Background can still appear in result callbacks. Permit classification-only models; don't force an actionable class. Use UTF-8/display limits and stable ID length constraints based on canonical protocol; do not truncate identity.

Examples (illustrative; not prevalidated models):
A: [rotate, shake] no background, result/transition by default; command dispatch only explicit with independent validated rearm/rejection policy.
B: [idle(background), rotate(command), shake(command)] one-shot, background rearm.
C: [idle(activity), rotate(command), shake(command), walk(activity), run(activity)] mixed policies; specify which states/release conditions rearm commands; idle callback valid.
D: [walk,run,jump,sit,stand] continuous no background, transitions.
E: [background,start,stop,next] KWS with utterance/recognition policy.
F: arbitrary order, custom labels and multiple backgrounds. Test 2, 3, 5, 16 classes and reject 17 until capacity explicitly extended.

## Policies
Result callback: every valid inference/window (or documented decimation), full ordered scores, selected class, quality/validity; no actuator implication. State policy: emit enter/exit/change after configurable stability/debounce/hysteresis; optional throttled periodic updates. Gesture policy: one hit per episode, threshold, smoothing, cooldown AND explicit rearm (background, designated release state, validated independent motion gate, or explicit application reset). No-background classifiers must not pretend threshold detects unknown: softmax can confidently classify idle/out-of-distribution as a command. Default result/transition only; no automatic one-shot command for no-background model without valid release policy. If an app deliberately chooses cooldown-repeat, clearly opt in, bound rate, document semantics and never use it for safety-critical actions. Mixed model class roles and policies can coexist; define ordering on transitions and deterministic per-class or group rearm. KWS uses utterance boundaries and speech policy, not IMU-specific windows. Do not duplicate existing smoothing; define reset on stale input, clock restart, overflow, stop, new model, and invalid samples. No event from invalid or stale scores. Score is not guaranteed calibrated probability. Handle unknown with explicit rejection/gate where validated, not a fictitious extra class.

## Package metadata
Canonical versioned format coordinated with Studio and SDK: model_id/version/digest, modality, feature profile, exact tensor shapes/types/quantization, operator/runtime requirements, class entries with index/id/name/role/policy and optional display labels/colors, thresholds and smoothing/rearm configuration, required sensor/rate/window/hop, resource requirements and provenance/evaluation. Hash exact model bytes and bind metadata to artifact; integrity is not authentication. Approved artifacts only, no private data. Validate before activation; preserve previous active model if candidate fails. Embedded model P0; persistent model P1.
Current IMU profile imu_si_50hz_100x6_v1: timestamped six-axis SI, 50Hz grid of 100 samples, accel /9.80665, gyro /4 rad/s, clip +/-4; preserve sensor-local axes. Reuse exact feature code, not a new approximation. Speech profile follows canonical evaluated KWS feature contract; do not mix old Goertzel with FFT Mel/TFLM inputs or use RTM2 for motion.
 
## Event shape
Model instance/identity/version/digest/generation, modality, class_id/name/index, role, event kind (result/enter/exit/recognition/status), selected score and optional ordered score vector/count, sample timestamp with clock domain, sequence, inference/preprocess timing and status. Use bounded copied payload or explicit borrowed lifetime. Stable class-filtered callback with user context; missing class fails explicitly. Unsubscribe and stop have defined in-flight semantics; no dispatch of stale generations. Model replacement requires revalidation of subscriptions or explicit invalidation; never remap an existing callback to a new index silently. Optional middleware adapter serializes canonical schema; no dependency on network for local events.
