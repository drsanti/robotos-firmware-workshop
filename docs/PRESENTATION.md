# ROBOTOS Firmware Workshop — 36-Slide Presentation Blueprint (Canva Ready)

- **เป้าหมาย**: สรุปเนื้อหา Workshop ทั้ง 20 Labs (`01`–`20`) โดยเน้น **Multi-threading (FreeRTOS)**, **Event-Driven Architecture**, และ **Callback Functions**
- **ภาษา**: เนื้อหาและคำอธิบายภาษาไทย + ศัพท์เทคนิค/ชื่อ API คงภาษาอังกฤษ
- **Theme ที่เลือก**: **3. Developer Terminal (Dark Charcoal, Code-First)**
  - Background: `#18181B` (Zinc Charcoal)
  - Card Surface: `#27272A` (Border: `#3F3F46`)
  - Code Box: `#09090B`
  - Primary Accent: `#4ADE80` (Terminal Green — ผลลัพธ์, Event สำเร็จ, Key Takeaways)
  - Secondary Accent: `#A78BFA` (Violet — FreeRTOS, Multi-threading, Edge AI)
  - Highlight / Pain Point: `#FB7185` (Coral — Blocking I/O, ข้อจำกัด Super-Loop, Alerts)
  - Text: `#FAFAFA` / Muted: `#A1A1AA`
  - Fonts: Noto Sans Thai / IBM Plex Sans Thai + Space Grotesk + JetBrains Mono

---

## Part 0 — เปิดเรื่อง & ภาพรวม (Slides 1–4)

### Slide 1 — Cover
- **Title**: จาก `while(1)` สู่ระบบ Edge AI แบบ Multi-Thread และ Event-Driven
- **Subtitle**: ROBOTOS Firmware Workshop (20 Labs) · ESP32-S3 · ESP-IDF v6.1
- **Visual**: Dark Charcoal cover + accent strip สี `#4ADE80` และ `#A78BFA`

### Slide 2 — Agenda & คำถามตั้งต้น
- **Title**: ทำไมโปรแกรม Embedded ถึงต้องออกจาก Super-Loop?
- **Points**:
  - โลกจริงไม่ได้มีแค่งานเดียว: จอ LCD, Touch, Sensor 50 Hz, Audio 16 kHz, AI Inference และ Host Link
  - เป้าหมายวันนี้: เข้าใจวิวัฒนาการ 4 ขั้น จาก **Polling → Multi-Threading → Callbacks → Pub/Sub**

### Slide 3 — Hardware Platform & Capability-Aware Design
- **Title**: 2 บอร์ด 1 Codebase ด้วย `bsp_caps()`
- **Points**:
  - `WS28P`: 320x240 LCD, Capacitive Touch, Speaker, Physical Buttons, 6-axis IMU
  - `ES3C28P`: 320x240 LCD, Capacitive Touch, Speaker, I2S Microphone, Addressable RGB LED
  - แนวคิด: ตรวจความสามารถตอน Runtime (`BOARD_CAP_IMU`, `BOARD_CAP_MIC`, `BOARD_CAP_BTN`, `BOARD_CAP_LED`)

### Slide 4 — Architecture Evolution Map (ทั้ง 20 Labs)
- **Title**: แผนที่สถาปัตยกรรมทั้ง 20 Labs
- **Points**:
  - **Act 1 (Polling)**: Labs `01`, `02`, `03`, `06`, `09`, `10`, `11`
  - **Act 2 (Multi-Thread & Queues)**: Labs `04`, `05`, `12`
  - **Act 3 (UI Callbacks)**: Labs `07`, `08`
  - **Act 4 (Event-Driven Edge AI)**: Labs `13`, `14`, `15`, `16`, `17`, `18`
  - **Act 5 (Connected Pub/Sub)**: Labs `19`, `20`

---

## Part 1 — Act 1: Super-Loop Polling & Limits (Slides 5–11)

### Slide 5 — Act 1 Divider
- **Title**: Act 1: Super-Loop Polling & ข้อจำกัด
- **Subtitle**: เมื่อทุกอย่างอยู่ใน `while(1)` เดียวกัน

### Slide 6 — Lab 01: `01-hello-display`
- **Title**: เริ่มต้น BSP, ตรวจ Capabilities และ PSRAM Framebuffer
- **Points**:
  - `bsp_init()` + `bsp_hw_model()` + `bsp_caps()`
  - จอง RGB565 Framebuffer ใน PSRAM (`bsp_fb_alloc()`)
  - อัปเดต Uptime, Free Heap, RGB LED ทุก 1 วินาที

### Slide 7 — Lab 02: `02-basic-graphics`
- **Title**: พิกัดจอ 320x240 และ Dirty-Region Flush
- **Points**:
  - RGB565 (`RBGFX_RGB(r,g,b)`), Lines, Rects, Circles, Annular Arcs
  - ส่งเฉพาะพื้นที่ที่เปลี่ยนขึ้นจอด้วย `rbgfx_flush()` เพื่อประหยัดแบนด์วิดท์ SPI

### Slide 8 — Lab 03: `03-button-input`
- **Title**: อ่านปุ่มกดแบบ Polling พร้อม 30 ms Software Debounce
- **Points**:
  - เช็ก `BOARD_CAP_BTN` และอ่าน `bsp_buttons()` ทุก 10 ms
  - ใช้ `bsp_mono_ns()` กรองสัญญาณสั่น 30 ms + นับขอบขาขึ้น/ขาลง (Rising/Falling Edge)
  - มี Touch Fallback สำหรับบอร์ดที่ไม่มีปุ่มจริง

### Slide 9 — Lab 06: `06-touch-input`
- **Title**: Polling Capacitive Touch (`x, y, event`)
- **Points**:
  - อ่าน `bsp_touch_read(&smp)` ทุก 15 ms (`DOWN`, `CONTACT`, `UP`)
  - วาดเส้นตามนิ้วแบบ Real-time
  - **ข้อจำกัด**: ถ้ายิ่งมีปุ่มเยอะ โค้ด `if (x, y)` ใน `while(1)` จะยิ่งพันกัน

### Slide 10 — Labs 09–10: IMU Acquisition & Physics (`09-imu-monitor`, `10-spirit-level`)
- **Title**: อ่านค่า 6-Axis IMU ที่ 50 Hz และการคำนวณมุมเอียง
- **Points**:
  - **Lab 09**: อ่าน Accel (`m/s^2`) + Gyro (`rad/s`) ทุก 20 ms พล็อตกราฟ 3 แกนด้วย `rb_chart_t`
  - **Lab 10**: ใช้ Low-pass filter + `atan2f()` คำนวณ Pitch/Roll วาดฟองระดับน้ำ (และข้อจำกัดเมื่อเกิด Dynamic Acceleration)

### Slide 11 — Lab 11 & Pain Point: `11-microphone-monitor`
- **Title**: 16 kHz Audio Input & จุดแตกหักของ Super-Loop
- **Points**:
  - **Lab 11**: อ่าน 16 kHz PCM (`bsp_audio_read()`), คำนวณ Peak / RMS / dBFS, วาด Waveform + 24-segment VU Meter
  - **Pain Point**: งานอย่าง `bsp_audio_write()` เป็น **Blocking I/O** (รอ I2S DMA) — ถ้ารันในลูปเดียวกับ UI จอจะค้างและ Touch จะไม่ตอบสนอง

---

## Part 2 — Act 2: Multi-Threading & FreeRTOS Queues (Slides 12–17)

### Slide 12 — Act 2 Divider
- **Title**: Act 2: แยกงานด้วย Multi-Threading (FreeRTOS)
- **Subtitle**: ปลดล็อก Blocking I/O และจัดระเบียบการเข้าถึงฮาร์ดแวร์

### Slide 13 — Lab 04: `04-audio-generator`
- **Title**: แยก Audio Task ออกจาก UI Loop
- **Points**:
  - `app_main`: รับ Touch เลือกความถี่ (`220`, `440`, `660`, `880 Hz`) และ Play/Mute
  - `audio_task` (`xTaskCreate`): สร้าง Sine wave 16 kHz ส่งเข้า `bsp_audio_write()` ต่อเนื่องโดย UI ไม่กระตุก

### Slide 14 — Lab 05: `05-sound-and-music`
- **Title**: Audio DSP Pipeline + Double-Tap Stop
- **Points**:
  - `synth_task` รัน `rb_sfx_vco_t` → `rb_sfx_adsr_t` → `rb_sfx_pcm16()`
  - UI Thread รับ **Double Tap** สั่งหยุดเล่นกลางคัน (`g_stop_req`) + `flush_audio_silence()` ล้าง I2S DMA

### Slide 15 — Live Demo Checkpoint 1 (Lab 05)
- **Title**: Live Demo 1: Multi-Task Audio + Responsive Touch UI
- **Points**:
  - กดเลือก Melody / Chime / Laser / Alert บนจอ 2x2 ขนาดใหญ่
  - ทดสอบ Double Tap หยุดเสียงทันทีกลางโน้ต

### Slide 16 — Lab 12: `12-freertos-multitasking` (Architecture)
- **Title**: กฎ **Strict Single-Owner** สำหรับ Embedded Multi-Threading
- **Points**:
  - `sensor_task` (Priority 6): เจ้าของ IMU/Mic แต่เพียงผู้เดียว
  - `audio_task` (Priority 5): เจ้าของ Audio DAC แต่เพียงผู้เดียว
  - `ui_task` (Priority 4): เจ้าของ LCD แต่เพียงผู้เดียว (ห้าม Task อื่นวาดจอตรงๆ)

### Slide 17 — Lab 12: Bounded Queues & Drop Accounting (+ Live Demo 2)
- **Title**: สื่อสารข้าม Thread อย่างปลอดภัยด้วย Bounded Queues
- **Points**:
  - ส่งข้อมูลผ่าน `g_ui_q` (16 slots) และ `g_audio_q` (4 slots) ด้วย `xQueueSend(..., 0)` แบบ Non-blocking
  - ถ้ารับไม่ทันให้นับ `drops` อย่างตรงไปตรงมา แทนการบล็อก Producer
  - **Live Demo 2**: เขย่าบอร์ด/ปรบมือ เพื่อดู `ALERT` + เสียงเตือน + ตัวนับ `Drops`

---

## Part 3 — Act 3: Event-Driven UI & Callback Functions (Slides 18–21)

### Slide 18 — Act 3 Divider
- **Title**: Act 3: Inversion of Control ด้วย Callback Functions
- **Subtitle**: เลิกถามซ้ำๆ ใน Loop — ให้ระบบเรียกฟังก์ชันเราเมื่อเกิด Event

### Slide 19 — Lab 07: `07-ui-widgets` (Declarative Layout)
- **Title**: จากการเช็กพิกัดเอง สู่ Declarative Widget Tree
- **Points**:
  - โครงสร้าง `rb_screen_t` → `rb_layout_t` → `rb_switch_t` / `rb_button_t` / `rb_slider_t`
  - ระบบจัดการ Geometry และ Hit-testing ให้อัตโนมัติ

### Slide 20 — Lab 07: Code Contrast (Polling vs Callback)
- **Title**: เทียบโค้ด: เช็กพิกัดเอง vs ลงทะเบียน Callback
- **Points**:
  - ซ้าย (Lab 06): เช็ก `if (smp.n > 0 && y > 68)` เองทุกรอบ
  - ขวา (Lab 07): ผูก `on_switch`, `on_slider`, `on_button` → `rb_*_feed_touch()` เรียก Callback เฉพาะตอนเกิด `CLICK` หรือ `CHANGE`

### Slide 21 — Lab 08: `08-dashboard`
- **Title**: Event-Driven Dashboard (Slider → Gauge → Chart)
- **Points**:
  - `on_slider_change` Callback อัปเดต `rb_gauge_t` (พร้อม Warning/Danger bands) ทันที
  - `rb_chart_t` เก็บ History 180 จุดต่อเนื่องจาก Setpoint ปัจจุบัน

---

## Part 4 — Act 4: Event-Driven Edge AI (Slides 22–30)

### Slide 22 — Act 4 Divider
- **Title**: Act 4: Event-Driven Edge AI
- **Subtitle**: ซ่อนความซับซ้อนของ TFLite Micro ไว้หลัง Service และ Callbacks

### Slide 23 — Lab 13: `13-motion-ai-inference`
- **Title**: Motion AI Pipeline ผ่าน `rb_ai_service_t`
- **Points**:
  - Service ดูแล Ring Buffer 50 Hz IMU, Windowing (100 samples), และการรัน TFLite Micro + ESP-NN INT8
  - แอปพลิเคชันแค่รอรับผลจาก Callback `rb_ai_on_result(..., on_motion_result)`
  - รองรับโหลดโมเดลจาก `tflm_models` partition พร้อม Fallback สู่โมเดลฝังตัว

### Slide 24 — Lab 16: `16-speech-ai-inference`
- **Title**: Speech AI (DS-CNN KWS) & Real-Time Audio Level
- **Points**:
  - `rb_ai_service_t` โหมด `RB_AI_MODALITY_KWS` (16 kHz Mic)
  - Callback `on_speech_ev` รับ Keyword + Confidence + Latency
  - ดึง `rb_ai_service_get_audio_level()` มาวาด VU Meter แบบ Real-time

### Slide 25 — Lab 14: `14-motion-ai-callbacks` (Class-ID Callbacks)
- **Title**: ลงทะเบียน Callback รายคลาสด้วย `rb_ai_on_class_id()`
- **Points**:
  - แยก Handler ชัดเจน: `"shake"` → `on_shake()` (ส่งเสียง), `"circle"` → `on_rotate()` (สลับหน้าจอ), `"lift"` → `on_lift()`
  - โค้ดสะอาดขึ้น ไม่ต้องเขียน `if (strcmp(ev->class_id, ...))` รวมกันในจุดเดียว

### Slide 26 — Lab 14: Event Policy (`ONE_SHOT` & `rb_ai_rearm`)
- **Title**: คุมการยิง Event ซ้ำด้วย Policy & Cooldown
- **Points**:
  - ปัญหา: ท่าทางค้างหรือสั่นทำให้ Callback ยิงรัวซ้ำหลายรอบ
  - ทางแก้: ตั้ง `RB_AI_POLICY_ONE_SHOT` + `cooldown_ms` แล้วให้ผู้ใช้กดปุ่ม Touch (`rb_ai_rearm()`) เพื่อ Arm รอบใหม่

### Slide 27 — Lab 17: `17-speech-ai-callbacks` (+ Live Demo 3)
- **Title**: Keyword Callbacks ควบคุม RGB LED, LCD และ Audio
- **Points**:
  - ผูกคำสั่งเสียง (`red`, `green`, `blue`, `off`, `start`, `stop`, `next`) เข้ากับ `on_keyword_cb()`
  - **Live Demo 3**: พูดคำสั่งใส่บอร์ด `ES3C28P` (หรือทำท่าทางบน `WS28P` ใน Lab 14) เพื่อดู Event ตอบสนองทันที

### Slide 28 — Lab 15: `15-dynamic-motion-models` (Hot-Swap)
- **Title**: สลับโมเดล AI กลางอากาศด้วย `rb_ai_load_embedded()`
- **Points**:
  - กดปุ่ม Touch สลับระหว่างโมเดล `4c`, `2c`, `3c`, `5c` โดยไม่ต้อง Build ใหม่
  - แสดงการ **Reject โมเดลเสีย / SHA-256 ผิด** โดย Transaction เดิมยังทำงานต่อได้ไม่แคร์ช

### Slide 29 — Lab 15: Softmax & Background Class Insight
- **Title**: ทำไมโมเดล 2 คลาส (ไม่มี `background`) ถึงทริกเกอร์มั่ว?
- **Points**:
  - Softmax บังคับผลรวมความน่าจะเป็น = 100% เสมอ
  - ถ้าไม่มีคลาส `idle` / `background` การเคลื่อนไหวแปลกปลอมจะถูกบังคับเลือกคลาสใดคลาสหนึ่ง

### Slide 30 — Lab 18: `18-ai-smart-controller`
- **Title**: รวมร่าง: Capability-Aware + Action Router + Safety State
- **Points**:
  - `WS28P` ใช้ IMU, `ES3C28P` ใช้ Speech อัตโนมัติ
  - `rb_ai_action_router_t` Map คลาส → สีจอ & RGB LED แบบ Declarative
  - มีปุ่ม **Arm / Disarm** คุม `rb_ai_service_start()` / `stop()` เพื่อความปลอดภัย

---

## Part 5 — Act 5: Connected Event-Driven Pub/Sub & Summary (Slides 31–36)

### Slide 31 — Act 5 Divider
- **Title**: Act 5: Connected Event-Driven System (Pub/Sub)
- **Subtitle**: ขยาย Event-Driven จากในบอร์ดออกสู่ Host ผ่าน USB-JTAG

### Slide 32 — Lab 19: `19-publish-subscribe` (Architecture)
- **Title**: Middleware Node (`rb_node_t`) & Framing
- **Points**:
  - `rb_transport_serial_t` ส่งข้อมูลแบบ **COBS + CRC-16**
  - Firmware **Publish** Telemetry (`0x61`) และ **Subscribe** คำสั่ง Host (`0x80`)

### Slide 33 — Lab 19: Bidirectional Event Flow
- **Title**: Telemetry Up & Command Callback Down
- **Points**:
  - `rb_spin_once(&g_node)` ทำงานร่วมกับ Loop
  - เมื่อ Host ส่งคำสั่ง `0x80` มา → `on_host_cmd()` Callback ถูกเรียกเพื่อเปิด/ปิด LED และอัปเดตการ์ดบน LCD

### Slide 34 — Lab 20: `20-ai-event-telemetry` (+ Live Demo 4)
- **Title**: Canonical Protobuf AI Telemetry (`0x2E`)
- **Points**:
  - เชื่อม `rb_ai_service_t` เข้ากับ `rb_node_t`
  - เมื่อ AI ได้ผลลัพธ์ → `on_ai_publish()` เข้ารหัสเป็น `Envelope + ClassificationEvent` (`RSP_MSG_ML_EVENT`)
  - **Live Demo 4**: เปิด `tools/host_event_monitor.py` ดู Event ไหลขึ้นคอมแบบ Real-time

### Slide 35 — Summary: 4 Design Rules จากทั้ง 20 Labs
- **Title**: 4 กฎทองของการออกแบบ Firmware
- **Points**:
  1. **Never Block UI/Sensor**: แยก Blocking I/O ไปอยู่ Task เฉพาะ (Labs 04–05)
  2. **Strict Single-Owner + Bounded Queues**: 1 ฮาร์ดแวร์ = 1 Task, นับ Drop เมื่อคิวเต็ม (Lab 12)
  3. **Callbacks & Policies**: แยก Event Detection ออกจาก Action Logic (Labs 07–08, 14, 17–18)
  4. **Same Event Pattern Everywhere**: จาก Widget → AI Service → Host Pub/Sub (Labs 19–20)

### Slide 36 — Closing & Q&A
- **Title**: ขอบคุณ & แหล่งข้อมูลเพิ่มเติม
- **Points**:
  - Workshop Repo: `robotos-firmware-workshop` (`projects/01`–`20`, `docs/BOARD-CONFIGURATION.md`)
  - รองรับทั้ง VS Code ESP-IDF Extension และ CLI (`idf.py --preset ws28p build`) บน Windows & macOS
