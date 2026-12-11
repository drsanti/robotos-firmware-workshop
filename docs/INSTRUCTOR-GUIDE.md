# Instructor guide — ROBOTOS Firmware Workshop

## Teaching intent

Teach engineering reasoning through complete applications. Explain what code does, how data moves, and why a design choice was made. Use [learning roadmap](LEARNING-ROADMAP.md) for self-study and the existing [180-minute plan](../WORKSHOP.md) for live delivery. The instructor can use each SOURCE-CODE.md independently, and participants can read it alongside main.c.

## Before the workshop

Confirm ESP-IDF v6.1, VS Code ESP-IDF extension, USB data cables, board SKU and port. Keep the repository layout intact. Check build/flash/monitor readiness and cold-build duration. Use existing preview verification and board presets; do not erase NVS/model data. Check the actual loaded model identity and class catalog for the AI track. A teacher should not promise accuracy or trained behavior for structural demonstration models. Review [STATUS.md](STATUS.md): recorded 32/32 builds and hardware targets are historical evidence; 60-minute endurance and full classroom dry run are still marked pending at the reviewed source baseline.

## Classroom rhythm

| Phase | Instructor | Learner |
| --- | --- | --- |
| Predict | Introduce architecture, show a short code excerpt and ask a question | Predict input/output and failure behavior |
| Build | Explain dependencies and board selection | Build the complete project |
| Flash | Confirm correct board/port and non-destructive workflow | Flash and observe |
| Investigate | Ask what evidence supports the explanation | Collect LCD/serial/host observations |
| Reflect | Contrast a design alternative and limitations | Answer knowledge-check questions |

Follow the time boxes and priority projects in WORKSHOP.md rather than trying to build all 20 in class. For WS28P focus on IMU and motion; for ES3C28P focus on microphone and speech. Reserve optional projects for instructor demos or self-study.

## Teaching prompts and expected reasoning

### 01 — [Hello Display](../projects/01-hello-display/SOURCE-CODE.md)

Ask: Why is a capability mask preferable to checking board names?

Follow-up questions: How much memory would a 480 × 320 RGB565 buffer require? Why is a delay not an accurate uptime measurement?

Expected reasoning: A mask describes actual features instead of assuming a fixed board SKU; 480 × 320 × 2 = 307,200 bytes; work and scheduling add to the delay.

Teaching context: RGB565 uses 16 bits per pixel: 320 × 240 × 2 = 153,600 bytes (150 KiB). The framebuffer is memory, not the LCD itself. A BSP separates application behavior from hardware-specific drivers.

Discuss limitations: The allocation/init failures leave serial behavior available; the program does not diagnose all NVS failures. Loop counters drift with work time. A production app should check initialization errors.

Evidence: Compare the capability line on both boards, watch HELLO output and note whether free heap stabilizes. Distinguish the physical LED from the simulated heartbeat circle.

### 02 — [Basic Graphics](../projects/02-basic-graphics/SOURCE-CODE.md)

Ask: Why does green have one extra bit?

Follow-up questions: How does a filled rectangle differ from a line? Why does a static scene need only one flush?

Expected reasoning: RGB565 allocates 6 bits to green; a filled rectangle covers an area while a line connects endpoints; an unchanged framebuffer need not be redrawn.

Teaching context: For conventional RGB565, red and blue have 32 representable levels and green has 64. Conceptually pack (R >> 3) << 11, (G >> 2) << 5 and B >> 3. Pixel coordinates increase rightwards and downwards; color depth is separate from resolution.

Discuss limitations: The layout includes fixed pixel positions suitable for the workshop screen; a different resolution may clip items. The SDK tracks drawing regions internally according to its public graphics interface; do not infer its private rasterizer.

Evidence: Identify the 40-pixel grid, compare line thicknesses and the filled arc against its background. Notice that a static scene stays visible without repeated rendering.

### 03 — [Button Input](../projects/03-button-input/SOURCE-CODE.md)

Ask: Why are raw_prev and debounced separate?

Follow-up questions: What happens if the mask changes during the stability window? Why is a held button not counted every loop?

Expected reasoning: The raw mask may bounce, while the debounced mask retains stable state; each change restarts the timer; held input produces no new edge.

Teaching context: 30,000,000 ns = 30 ms. For old mask P and new mask N, rising bits = N & ~P, falling bits = P & ~N. Debouncing is temporal filtering, not simply delaying after each button press.

Discuss limitations: The touch path has no separate 30 ms debounce; a failed read can be interpreted as release. Simultaneous changed bits count as one mask event, not one event per button. Polling can miss short pulses.

Evidence: Hold a button, release it, then tap the screen. Compare BTN and TOUCH_BTN logs and check counters. On a board with no physical button, use touch.

### 04 — [Audio Generator](../projects/04-audio-generator/SOURCE-CODE.md)

Ask: Why is PCM interleaved?

Follow-up questions: What does phase continuity achieve? How many samples per cycle at 880 Hz?

Expected reasoning: Stereo frames contain two channel samples; retaining phase avoids discontinuity at chunk boundaries; 16000/880 ≈ 18.18 samples per cycle.

Teaching context: x[n] = A sin(2π f n / fs + φ). At 440 Hz, fs/f ≈ 36.36 samples per cycle. A chunk represents 256/16000 = 16 ms and uses 1024 bytes of stereo PCM. A=6500 is about 19.8% of signed 16-bit full scale, independent of the volume setting.

Discuss limitations: Volatile flags are a simple demo handoff, not a general synchronization mechanism. Mute stops submission rather than explicitly flushing queued samples; frequency changes are applied at chunk boundaries. Return values of writes/task creation are not checked.

Evidence: Start at 220 Hz, compare 440 and 880 Hz, then mute. Listen at a comfortable volume; observe the serial messages and button state.

### 05 — [Sound and Music](../projects/05-sound-and-music/SOURCE-CODE.md)

Ask: What is the difference between frequency and envelope?

Follow-up questions: Why can a square wave sound brighter? What happens when a second request arrives during a note sequence?

Expected reasoning: The oscillator sets waveform/frequency, the envelope controls amplitude; square waves have odd harmonics; a single pending request may be overwritten.

Teaching context: ADSR means attack, decay, sustain, release. A waveform controls spectral content while an envelope controls amplitude over time. For a 220 ms note, gate-off at 165 ms leaves only 55 ms before output ends, shorter than the configured 60 ms release.

Discuss limitations: Rapid requests can overwrite each other, status is not playback completion, and release can be truncated. No queue or polyphony is implemented. Keep listening volume comfortable.

Evidence: Compare melody, chime, laser and alert; identify pitch sweep, timbre and note sequence. Press several buttons during playback and observe request behavior.

### 06 — [Touch Input](../projects/06-touch-input/SOURCE-CODE.md)

Ask: Why reset the previous point on release?

Follow-up questions: What does smp.n represent? How does polling rate affect drawing?

Expected reasoning: Reset separates strokes; n is contact count; slower sampling creates longer segments and misses detail.

Teaching context: Sampled touch creates discrete points, not a continuous path; drawing lines interpolates between readings. The previous point is state stored across loop iterations.

Discuss limitations: Only the first contact is tracked; contact identity and multi-touch gestures are not implemented. Moving above the drawing region does not reset the previous valid point, so re-entry can connect across the gap.

Evidence: Draw slowly, then quickly; lift and begin another stroke. Compare coordinates near the screen edges and observe touch logs.

### 07 — [UI Widgets](../projects/07-ui-widgets/SOURCE-CODE.md)

Ask: Why centralize synchronization in one function?

Follow-up questions: Why does brightness change while LED is off? What happens when Reset is clicked twice?

Expected reasoning: A shared update path keeps representations consistent; brightness is stored even while off; reset increments its counter each time.

Teaching context: State is the source of truth; visual controls and the physical LED represent it. Integer arithmetic truncates the 0–128 mapping. The RESET label means reset settings, not clear the click counter.

Discuss limitations: Do not assume programmatic setters invoke callbacks; sync_outputs is explicitly called. Percentage is a command level, not calibrated optical brightness.

Evidence: Toggle off and move the slider, then toggle on. Press Reset and check brightness, switch and increasing click count. Compare LCD state on boards regardless of LED availability.

### 08 — [Dashboard](../projects/08-dashboard/SOURCE-CODE.md)

Ask: Why are gauge and chart updated at different rates?

Follow-up questions: How many history frames represent 5 s nominally? How would a real sensor change the data source?

Expected reasoning: Gauge responds immediately and chart samples periodically; about 50 frames in five seconds nominally; replace setpoint with measured data and an appropriate scale.

Teaching context: At nominal 10 frames/s, 180 frames span about 18 seconds. This is an iteration-derived estimate, not a timestamped measurement. A gauge summarizes current value; history exposes trends.

Discuss limitations: Load is a synthetic setpoint, not real utilization. Rendering overhead affects sampling timing; history is not durable storage.

Evidence: Move slider across 65 and 85; hold it, then move again. Compare gauge response with the slower history curve.

### 09 — [IMU Monitor](../projects/09-imu-monitor/SOURCE-CODE.md)

Ask: Why does a stationary accelerometer read gravity?

Follow-up questions: Why is gyro not orientation? How does rendering affect sampling timing?

Expected reasoning: An accelerometer measures specific force, including support against gravity at rest; gyro measures angular velocity; display work lengthens the loop.

Teaching context: Acceleration is in m/s² and angular velocity in rad/s. At rest the accelerometer norm is approximately 9.81 m/s² and gyro ideally near zero. 180 × 3 × 4 = 2160 bytes; nominal history is 3.6 s.

Discuss limitations: Sensor errors skip data rather than inventing measurements. Labels are decimated and display range can saturate; axes and calibration depend on board orientation.

Evidence: Place the board still, rotate slowly, then hold at a different orientation. Compare acceleration norm and gyro values; identify why the gyro is not an angle.

### 10 — [Spirit Level](../projects/10-spirit-level/SOURCE-CODE.md)

Ask: Why does linear acceleration cause false tilt?

Follow-up questions: Why clamp a vector instead of each coordinate? Why is yaw missing?

Expected reasoning: Acceleration contaminates gravity-only tilt; vector scaling preserves direction; gravity alone does not resolve yaw.

Teaching context: Roll = atan2(ay,az); pitch = atan2(−ax, sqrt(ay²+az²)); convert rad to degrees by 180/π. Low-pass y[k]=0.7y[k−1]+0.3x[k]. This is gravity-based tilt, not sensor fusion.

Discuss limitations: Accelerometers cannot separate gravity and linear acceleration from one sample. Yaw is not estimated. This implementation uses raw rbgfx, not rb_level_t, despite the header comment; it is not a calibrated measuring instrument.

Evidence: Place flat, tilt gently, then move the board without changing orientation. Observe how transient acceleration disturbs the bubble. Compare raw angle readouts and filtered motion.

### 11 — [Microphone Monitor](../projects/11-microphone-monitor/SOURCE-CODE.md)

Ask: Why use a double sum of squares?

Follow-up questions: Why is RMS more representative than peak for sustained sound? What does −6 dBFS mean?

Expected reasoning: Double accumulation limits overflow/precision loss; RMS incorporates the entire sample block; −6 dBFS is approximately half-scale RMS.

Teaching context: Peak=max |x|; RMS=sqrt(sum(x²)/N); dBFS=20 log10(RMS/32768). Half-scale RMS is about −6.02 dBFS. At 16 kHz, 256 frames represent 16 ms, but elapsed loop time includes processing.

Discuss limitations: dBFS is digital level, not calibrated sound pressure dB SPL. A clipped display trace need not mean PCM clipping. Actual implementation draws its own meter and waveform rather than rb_vu_t/rb_chart_t.

Evidence: Observe quiet room versus speaking at comfortable distance. Compare transient peak with RMS; watch the peak-hold marker decay. Avoid loud sounds close to the microphone.

### 12 — [FreeRTOS Multitasking](../projects/12-freertos-multitasking/SOURCE-CODE.md)

Ask: What happens when the UI queue is full?

Follow-up questions: Why not render from the sensor task? Why can an audio alert be dropped?

Expected reasoning: A zero-wait full queue rejects the new item; dedicated ownership reduces interference; an audio queue can fill, and its send result is ignored.

Teaching context: At a nominal 50 samples/s the 16-entry queue represents about 320 ms of arrivals; full queue rejects newest messages here. Single-owner UI avoids concurrent widget writes, but shared codec input/output still requires correct driver initialization and concurrency contracts.

Discuss limitations: Queue/task creation is not checked; audio-init ordering and shared codec access should be audited before production. Priorities do not alone guarantee deadlines. A failed audio send is not counted.

Evidence: Observe motion or audio alert and chart; monitor sequence and drops on screen. Contrast threshold logic with later AI examples.

### 13 — [Motion AI Inference](../projects/13-motion-ai-inference/SOURCE-CODE.md)

Ask: What is a model package versus a model tensor?

Follow-up questions: Why is hop shorter than window? Why is infer_us not gesture-to-action latency?

Expected reasoning: Package includes identity, metadata and model bytes; overlapping windows update more frequently; inference duration excludes acquisition and other delays.

Teaching context: 100 samples / 50 Hz = 2 s nominal window; 200 ms hop = 10 new samples and 90% overlap for the fallback configuration. Inference compute latency is not the entire recognition latency; score is not measured accuracy.

Discuss limitations: UI only shows four bars; metadata can differ for a deployed model. Event struct is shared with the UI using a volatile flag, which is not atomic snapshot protection. No accuracy claim follows from a high score.

Evidence: Observe idle then shake, circle and lift with the fallback if active; read the actual model ID and compare score distribution and latency. A deployed model may have different classes.

### 14 — [Motion AI Callbacks](../projects/14-motion-ai-callbacks/SOURCE-CODE.md)

Ask: Why bind by class ID rather than index?

Follow-up questions: Why use a separate audio task? How does recognition differ from raw result?

Expected reasoning: Stable IDs survive reordered tensor positions; separate audio task avoids generating PCM inside the event callback; recognition applies policy beyond a raw result.

Teaching context: One-shot recognition is event policy, not classifier architecture. Cooldown and rearm control when repeated recognition is meaningful. 1024/16000=64 ms tone; silence chunks add 96 ms of submitted PCM.

Discuss limitations: Registration return codes are ignored; deployed models without these IDs may not trigger actions. Shared flags/counters can lose/coalesce events; a real controller should synchronize and validate subscriptions.

Evidence: Observe the three gestures, repeat one, then touch rearm and compare counters and CB_* logs. Use active model classes, not old rotate descriptions.

### 15 — [Dynamic Motion Models](../projects/15-dynamic-motion-models/SOURCE-CODE.md)

Ask: Why include metadata and digest?

Follow-up questions: What is generation for? Why is no-background softmax not unknown rejection?

Expected reasoning: Metadata checks compatibility and digest checks integrity; generation identifies model activation; closed-set scores do not reliably reject novel movement.

Teaching context: 4c trained: idle/shake/circle/lift. 2c structural: rotate/shake, no background; rotate transition, shake one-shot explicitly allowed. 3c: idle background, rotate/shake transitions. 5c adds walk/run transitions. A two-class softmax always distributes score across known labels; it cannot reliably reject unseen motion. Demo models were not trained on human recordings.

Discuss limitations: Model swap and async event/UI handoff deserve synchronization review. The old cached UI event can remain visible briefly; do not confuse it with current generation. Structural demo models do not demonstrate validated gesture accuracy.

Evidence: Select 4c, 2c, 3c, 5c and record generation and classes; press Bad and verify nonzero return plus continued previous-model results. Compare behavior on stillness without treating demo classifications as accurate.

### 16 — [Speech AI Inference](../projects/16-speech-ai-inference/SOURCE-CODE.md)

Ask: Why is KWS different from transcription?

Follow-up questions: Why use active metadata? Can loudness alone identify a keyword?

Expected reasoning: KWS classifies a limited vocabulary; active metadata prevents stale assumptions; amplitude alone does not identify words.

Teaching context: Keyword spotting is classification of limited utterances, not open-ended transcription. Model-specific preprocessing is handled in the binary SDK; consult its public contract. Score and acoustic level measure different things.

Discuss limitations: The embedded model and a persisted model may have different class lists; do not assert fixed keywords. Only four score bars are visible. Shared event copy is not a synchronized snapshot; no real-time or accuracy guarantee.

Evidence: Read the active model ID; use its known words (status records red/green/blue/_background for the verified deployed model). Compare silence, speech and unrelated words. Check ready, armed and drops.

### 17 — [Speech AI Callbacks](../projects/17-speech-ai-callbacks/SOURCE-CODE.md)

Ask: Why filter by COMMAND role?

Follow-up questions: Why not attach every result to an actuator? How would you support a new vocabulary?

Expected reasoning: Command-role filtering excludes background classes; recognition policy reduces unwanted actions; discover classes and extend action mappings.

Teaching context: A mapping layer decouples vocabulary from output behavior. Recognition policy differs from per-inference RESULT. A 768-frame tone at 16 kHz represents 48 ms.

Discuss limitations: Active model may lack off or start/stop/next; those are aliases in app logic, not promised trained classes. Callback registration and audio writes are not checked. A single beep flag can coalesce events; shared strings are unsynchronized.

Evidence: Speak only supported keywords and compare LED, LCD and SPEECH_CB logs. Try an unrelated word and note whether it produces a command without assuming rejection is perfect.

### 18 — [AI Smart Controller](../projects/18-ai-smart-controller/SOURCE-CODE.md)

Ask: Why choose capability instead of hard-code SKU?

Follow-up questions: Why do KWS and IMU use different event kinds? Why is software arm not a safety-rated interlock?

Expected reasoning: Capability selection is portable; KWS uses RESULT with threshold and IMU uses RECOGNITION; software gating is not a certified safety interlock.

Teaching context: State machine: ARMED → touch → DISARMED → touch → ARMED. Action gating is independent of model classification. KWS RESULT can trigger repeatedly; IMU RECOGNITION is policy-filtered.

Discuss limitations: Start/stop and binding return codes are partly ignored. All-zero RGB does not actively write off in on_ctrl_action; the example is not a safety interlock. Do not connect hazardous actuators. Shared callback state deserves synchronization.

Evidence: Try a supported gesture/keyword, disarm and repeat, then rearm. Observe count, state and LED. Compare modality on each board.

### 19 — [Publish Subscribe](../projects/19-publish-subscribe/SOURCE-CODE.md)

Ask: Why frame a serial byte stream?

Follow-up questions: Why does CRC not authenticate a command? What wire compatibility assumptions does a packed struct make?

Expected reasoning: Framing identifies packet boundaries; CRC detects accidental corruption but does not authenticate; layout, byte order and numeric representation must agree.

Teaching context: COBS framing reserves a delimiter so arbitrary binary bytes can travel as frames. CRC-16/XMODEM detects accidental corruption, not authenticity. A packed struct is a platform-dependent wire contract, unlike a self-describing schema.

Discuss limitations: Do not call the synthetic metric a microphone reading. Uptime wraps at 32-bit milliseconds (~49.7 days). Publish returns are ignored; no delivery acknowledgment or authorization is implemented.

Evidence: From repository root run python tools/host_event_monitor.py --port YOUR_PORT; optional --toggle-every 3. Compare host telemetry and LCD command counter. WS28P may report az; ES3C28P uses synthetic sequence.

### 20 — [AI Event Telemetry](../projects/20-ai-event-telemetry/SOURCE-CODE.md)

Ask: Why encode an envelope instead of memcpy a C struct?

Follow-up questions: What is the difference between score and a recognition event? Why must a host interpret clock domain and generation?

Expected reasoning: A schema decouples wire format from C struct layout; scores represent model output while recognition applies policy; clocks and generations affect interpretation of timestamps and events.

Teaching context: Protobuf serializes structured fields into a schema-based binary format; COBS/CRC provide transport framing/integrity separately. Event metadata includes model identity, generation, sequence, clock domain, score and timing at the public API level. Verify encoded fields with the contract, not assumptions about raw structs.

Discuss limitations: g_pub_cnt counts successful encodes followed by attempted publish, not confirmed delivery. Shared UI fields can be inconsistent across updates. Monotonic event time is not Unix wall time. This is USB-serial telemetry, not MQTT or cloud networking.

Evidence: Run python tools/host_event_monitor.py --port YOUR_PORT from repo root. Move WS28P or speak a supported keyword on ES3C28P; compare host event and LCD. Result stream can include background or idle.


## Formative assessment rubric

Use four criteria, each scored 0–2: architecture/data flow, API understanding, observation evidence, engineering limitation. 0 = absent/incorrect, 1 = partial, 2 = accurate with evidence. This is an optional instructor rubric, not a course grade policy. Learners do not need to modify firmware to demonstrate understanding.

## Documentation maintenance

When main.c, board presets or SDK contracts change, update the corresponding walkthrough and README. Review code excerpts against source, diagram paths, model roles and IDs, units and timing, and relative links. Mark inferred theory separately from actual runtime behavior. Do not disclose private binary SDK source. Do not change firmware or CI solely to satisfy a documentation review.
