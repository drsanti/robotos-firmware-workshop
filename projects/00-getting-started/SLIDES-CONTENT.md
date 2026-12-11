# เอกสารออกแบบเนื้อหาสไลด์ 28 หน้า: `00-getting-started`

เอกสารนี้จัดทำขึ้นเพื่อเป็น **ต้นฉบับเนื้อหา (Content Specification)** สำหรับผู้สอนและสำหรับส่งให้ **AI Agent ของ Ternion Presenter** (หรือแปลงเป็น `ternion-deck-draft` JSON ตาม [`docs/ai/external-ai-deck-guide.md`](../../../ternion-presenter/docs/ai/external-ai-deck-guide.md)) โดยอ้างอิงโค้ดและ API จริงจาก [LABSHEET.md](LABSHEET.md), [ui_plain.h](main/ui_plain.h) และ [main.c](main/main.c) ทั้งหมด

---

## กฎกลางสำหรับ AI Agent ของ Ternion Presenter

- **ภาษา:** เนื้อหาสไลด์และ Speaker Notes ใช้ภาษาไทย ส่วนชื่อฟังก์ชัน API, ประเภทข้อมูล, คำสั่ง CLI และโค้ด C ให้คงภาษาอังกฤษตามต้นฉบับ
- **ห้ามแต่ง API ขึ้นมาเอง:** ใช้เฉพาะ API จริงของโปรเจกต์ `00-getting-started`:
  - System / BSP: `nvs_flash_init()`, `bsp_init()`, `bsp_hw_model()`, `bsp_caps()`, `bsp_mono_ns()`, `bsp_led_rgb(r, g, b)`, `bsp_buttons()`, `bsp_imu_read(acc, gyro)`
  - Capability Flags: `BOARD_CAP_IMU`, `BOARD_CAP_MIC`, `BOARD_CAP_BTN`, `BOARD_CAP_LED`
  - Plain UI (`ui_plain.h`): `ui_init()`, `ui_clear()`, `ui_print(line, fmt, ...)` (จอ 320×240 แสดงข้อความ 10 บรรทัด: `0..9`)
  - FreeRTOS: `xTaskCreate()`, `vTaskDelay()`, `pdMS_TO_TICKS()`, `xQueueCreate()`, `xQueueSend()`, `xQueueReceive()`, `portMAX_DELAY`
- **กติกา Layout ตาม `deck-draft.schema.json`:**
  - ห้ามใช้ `layout` เดิมซ้ำกัน 3 หน้าติดกัน
  - สไลด์ `code` ยาวไม่เกิน **14 บรรทัด** ต่อหน้า (คัดเฉพาะส่วนแกนหลักมาอธิบาย)
  - สไลด์ `diagram` มี 2–6 กล่อง ใช้ `node_shape` ที่ถูกต้อง
  - Theme แนะนำ: **`Cyber Lime`** (โทนมืดสำหรับ Live Coding)

---

## รายละเอียดเนื้อหาทั้ง 28 สไลด์

### Slide 1 — ปก (Title)
- **Layout:** `title`
- **Title:** `00-getting-started: Firmware & FreeRTOS`
- **Subtitle:** `Live Coding ทีละขั้นบนบอร์ด WS28P — แยก UI ออกจาก Logic ด้วย Event-Driven Architecture`
- **สาระสำคัญ:** เปิดคาบเรียนด้วยการบอกเป้าหมายว่าผู้เรียนจะได้เขียนโค้ดภาษา C บน ESP-IDF ทีละขั้นจากศูนย์จนสร้างระบบ Event-Driven หลาย Task ได้จริงบนบอร์ด `ws28p`
- **Speaker Notes:** ยินดีต้อนรับสู่แล็บ 00-getting-started ครับ วันนี้เราจะเขียนเฟิร์มแวร์แบบ Live Coding ทีละขั้นตอนบนบอร์ด WS28P โดยเข้าใจทั้งทฤษฎีเบื้องหลังและโค้ดจริงควบคู่กันไป

---

### Slide 2 — เป้าหมายและโครงสร้างโปรเจกต์
- **Layout:** `icon_grid` (`reveal: "rise"`)
- **Title:** `เป้าหมายและโครงสร้างของ Lab นี้`
- **Items (4 ช่อง):**
  1. `Cpu` | **main.c Logic** | เขียนเฉพาะ System Init, Sensor, Actuator, Callback และ FreeRTOS
  2. `Monitor` | **ui_plain.c แยกไฟล์** | แยกโค้ดจอ LCD 320×240 (10 บรรทัด) ออกไปไว้ใน `ui_plain.c`
  3. `SlidersHorizontal` | **บอร์ด WS28P** | คอมไพล์ด้วย `idf.py --preset ws28p build` ที่มี Switch + IMU + RGB LED
  4. `Terminal` | **Step-by-Step** | เข้าใจทฤษฎีด้วยภาพก่อน แล้วค่อยวางโค้ดลง `main.c` เพื่อรันดูผลทีละขั้น
- **สาระสำคัญ:** ผู้เรียนระดับเริ่มต้นไม่ควรถูกโค้ดกราฟิก LVGL หรือ Framebuffer มาบดบังความเข้าใจเรื่อง Embedded & RTOS
- **Speaker Notes:** โครงสร้างแล็บนี้ออกแบบให้ผู้เริ่มต้นโฟกัสที่ Logic ใน main.c โดยไม่ต้องกังวลกับโค้ดวาดหน้าจอที่ซับซ้อน

---

### Slide 3 — สถาปัตยกรรมแยก UI ออกจาก Logic
- **Layout:** `diagram` (`node_shape: "rect"`, `direction: "horizontal"`)
- **Title:** `สถาปัตยกรรม: แยก UI ออกจาก Application Logic`
- **Boxes (4 กล่อง):** `main.c (Logic & FreeRTOS)` → `ui_plain.h (3 Functions)` → `ui_plain.c (Framebuffer)` → `LCD 320x240 (10 Lines)`
- **Links:** `0>1:ui_print()`, `1>2:เรนเดอร์ตัวอักษร`, `2>3:แสดงผล 10 บรรทัด`
- **Caption:** `main.c เรียกเพียง ui_init(), ui_clear(), ui_print(line, fmt, ...) โดยไม่ยุ่งกับกราฟิก`
- **สาระสำคัญ:** อธิบายขอบเขตของโมดูล `ui_plain.h` ที่มีฟังก์ชันเพียง 3 ตัว ทำให้ `main.c` สั้น อ่านง่าย และอธิบายได้บรรทัดต่อบรรทัด
- **Speaker Notes:** ดูภาพสถาปัตยกรรมครับ main.c จะเรียกแค่ ui_init กับ ui_print เพื่อพิมพ์ข้อความลงบรรทัดที่ 0 ถึง 9 เท่านั้น ทำให้โค้ดสะอาดมาก

---

### Slide 4 — ทำไมต้องแยก `ui_plain.c`?
- **Layout:** `two_column` (`reveal: "fade"`)
- **Title:** `ทำไมต้องแยก ui_plain.c ออกจาก main.c?`
- **Left (`ถ้ารวมทุกอย่างใน main.c`):** โค้ดยาวหลายร้อยบรรทัด ปะปนระหว่างโค้ดวาดพิกเซลกับลอจิกควบคุมฮาร์ดแวร์ ทำให้ผู้เรียนหลงประเด็นและแก้บั๊กยาก
- **Right (`เมื่อแยกผ่าน ui_plain.h`):** `main.c` เหลือเฉพาะ Init, Sensor, Actuator, Callback และ FreeRTOS Task ส่วน UI เปลี่ยนทีหลังได้โดยไม่กระทบ Logic
- **สาระสำคัญ:** เน้นแนวคิด **Separation of Concerns** ซึ่งเป็นพื้นฐานวิศวกรรมซอฟต์แวร์สำหรับ Firmware
- **Speaker Notes:** หลักการนี้เรียกว่า Separation of Concerns ครับ เวลาสอนสดเราจึงอ่าน main.c ได้บรรทัดต่อบรรทัดอย่างชัดเจน

---

### Slide 5 — Step 1 Theory: ลำดับการบูตและตรวจความสามารถบอร์ด
- **Layout:** `diagram` (`node_shape: "chip"`, `direction: "horizontal"`)
- **Title:** `Step 1 Theory: Boot Sequence & Capability Check`
- **Boxes:** `nvs_flash_init()` → `bsp_init()` → `ui_init()` → `bsp_caps() Bitmask`
- **Caption:** `ตรวจสอบ bsp_caps() ก่อนใช้งาน IMU, Button หรือ LED เพื่อไม่ให้โค้ดพังเมื่อย้ายบอร์ด`
- **สาระสำคัญ:** อธิบายว่าทำไมต้องเริ่มจาก NVS Flash (`nvs_flash_init`) ต่อด้วย Board Support Package (`bsp_init`) แล้วจึงเตรียมจอ (`ui_init`) จากนั้นใช้ Bitmask (`BOARD_CAP_IMU`, `BOARD_CAP_BTN`, `BOARD_CAP_LED`) ตรวจฮาร์ดแวร์ที่มีจริง
- **Speaker Notes:** ใน Step 1 ก่อนจะอ่านเซนเซอร์หรือสั่ง LED เราต้องปลุก NVS และ BSP ให้พร้อม แล้วถามบอร์ดผ่าน bsp_caps() ว่ามีอุปกรณ์อะไรให้ใช้บ้างครับ

---

### Slide 6 — Step 1 Code: System Initialize & Board Info
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 1 Code: เริ่มต้นระบบและตรวจ Capabilities`
- **Code (11 บรรทัด):**
```c
nvs_flash_init();
bsp_init();
ui_init();

const char *board = bsp_hw_model();
uint32_t caps = bsp_caps();

ui_print(0, "=== 00 Getting Started ===");
ui_print(1, "Step 1: System Ready");
ui_print(2, "Board: %s", board);
ui_print(3, "IMU:%d MIC:%d BTN:%d LED:%d", /* bitmask */);
```
- **Highlight:** `[1, 2, 6, 10]`
- **Caption:** `บนบอร์ด ws28p จะแสดง IMU:1 MIC:0 BTN:1 LED:1 บนจอ LCD ทันที`
- **สาระสำคัญ:** เชื่อมโยงโค้ดจริงใน `main.c` กับผลลัพธ์ที่ปรากฏบนจอ LCD และ Serial Monitor
- **Speaker Notes:** ดูโค้ด Step 1 ครับ เราเตรียมระบบ 3 บรรทัดแรก จากนั้นอ่านชื่อบอร์ดและ Capability Bitmask แล้วพิมพ์ขึ้นจอ LCD บรรทัด 0 ถึง 3

---

### Slide 7 — Step 2 Theory: Actuator & Non-Blocking Delay
- **Layout:** `statement`
- **Eyebrow:** `Step 2 · Actuator Control & FreeRTOS Timing`
- **Statement:** `การหน่วงเวลาใน FreeRTOS ต้องใช้ vTaskDelay() เพื่อคืน CPU ให้ระบบ ไม่ใช้ Busy-Wait ที่ทำให้ CPU ค้าง`
- **สาระสำคัญ:** ปูพื้นฐานก่อนสั่งไฟ RGB LED กระพริบ ว่าทำไมใน RTOS จึงห้ามใช้ลูปนับเลขเปล่าๆ (`busy-wait`) แต่ต้องใช้ `vTaskDelay(pdMS_TO_TICKS(ms))`
- **Speaker Notes:** ใน Step 2 เราจะเริ่มสั่ง RGB LED สีแดง เขียว น้ำเงิน แต่หัวใจสำคัญไม่ได้อยู่ที่สีไฟครับ แต่อยู่ที่วิธีรอเวลาด้วย vTaskDelay

---

### Slide 8 — Step 2 Theory: วงจรชีวิตของ Task (Ready / Running / Blocked)
- **Layout:** `diagram` (`node_shape: "rect"`, `direction: "horizontal"`)
- **Title:** `Step 2 Theory: FreeRTOS Task State เมื่อเรียก vTaskDelay()`
- **Boxes:** `Ready (พร้อมทำงาน)` → `Running (กำลังใช้ CPU)` → `Blocked (หลับรอ Tick)`
- **Links:** `0>1:Scheduler เลือก`, `1>2:vTaskDelay()`, `2>0:ครบเวลา ms`
- **Caption:** `ระหว่างอยู่ในสถานะ Blocked ตัว CPU ว่างไปทำงานอื่น และ Idle Task รีเซ็ต Watchdog ได้`
- **สาระสำคัญ:** อธิบาย 3 สถานะหลักของ FreeRTOS Task เพื่อให้เห็นภาพว่าทำไม `while(1)` ที่มี `vTaskDelay` จึงไม่ทำให้ระบบค้าง
- **Speaker Notes:** เมื่อ Task เรียก vTaskDelay มันจะย้ายจาก Running ไป Blocked เพื่อให้ Scheduler เอา Task อื่นขึ้นมาใช้ CPU แทนครับ

---

### Slide 9 — Step 2 Code: ควบคุม RGB LED ด้วย `bsp_led_rgb`
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 2 Code: สั่ง RGB LED พร้อม vTaskDelay`
- **Code (11 บรรทัด):**
```c
while (1) {
    if (has_led) bsp_led_rgb(60, 0, 0);   /* Red */
    ui_print(3, "LED: RED");
    vTaskDelay(pdMS_TO_TICKS(500));

    if (has_led) bsp_led_rgb(0, 60, 0);   /* Green */
    ui_print(3, "LED: GREEN");
    vTaskDelay(pdMS_TO_TICKS(500));
    /* Blue & Off follow the same pattern */
}
```
- **Highlight:** `[2, 4, 6]`
- **Caption:** `pdMS_TO_TICKS(500) แปลง 500 ms เป็น Tick อย่างแม่นยำโดยไม่ขึ้นกับค่า Tick Rate`
- **สาระสำคัญ:** แสดงการใช้ `bsp_led_rgb(r, g, b)` คู่กับ `ui_print(3, ...)` และ `vTaskDelay(pdMS_TO_TICKS(500))`
- **Speaker Notes:** โค้ดนี้สลับสีไฟแดง-เขียวทุก 500 มิลลิวินาที สังเกตว่าเราเช็ก has_led จาก bsp_caps() ก่อนสั่งงานเสมอ

---

### Slide 10 — Step 3 Theory: ปัญหา Contact Bounce ของสวิตช์
- **Layout:** `two_column` (`reveal: "fly_left"`)
- **Title:** `Step 3 Theory: ทำไมอ่านสวิตช์ตรงๆ แล้วนับเบิ้ล?`
- **Left (`สัญญาณดิบ (Contact Bounce)`):** หน้าสัมผัสโลหะกระเด้ง 5–20 ms หลังการกด 1 ครั้ง ทำให้โค้ดที่อ่านทันทีเห็นเป็น 0-1-0-1 หลายรอบ
- **Right (`Software Debounce 30 ms`):** จับเวลาด้วย `bsp_mono_ns()` ถ้าระดับสัญญาณนิ่งต่อเนื่องครบ `30,000,000 ns` (30 ms) จึงยอมรับว่าเปลี่ยนสถานะจริง
- **สาระสำคัญ:** อธิบายปัญหาทางกลของปุ่มกด และเหตุผลที่ใช้ตัวเลข `30000000ULL` นาโนวินาทีใน `LABSHEET.md`
- **Speaker Notes:** เวลากดปุ่ม 1 ครั้ง หน้าสัมผัสโลหะจะเด้งไปมาหลายรอบในช่วงไม่กี่มิลลิวินาที เราจึงต้องกรองด้วย Software Debounce 30 มิลลิวินาทีครับ

---

### Slide 11 — Step 3 Theory: ลำดับการทำงานของ 30 ms Debounce
- **Layout:** `diagram` (`node_shape: "switch"`, `direction: "horizontal"`)
- **Title:** `Step 3 Theory: ขั้นตอนกรองสัญญาณปุ่มด้วย bsp_mono_ns()`
- **Boxes:** `อ่าน bsp_buttons()` → `raw != raw_prev ?` → `รอครบ 30 ms` → `อัปเดต stable & นับ`
- **Links:** `0>1:ทุก 10 ms`, `1>2:รีเซ็ตเวลา`, `2>3:นิ่ง >= 30 ms`
- **Caption:** `เฉพาะขอบขาขึ้น (pressed && prev == 0u) เท่านั้นที่เพิ่ม press_count`
- **สาระสำคัญ:** แสดง Logic ของ `raw_prev`, `last_change_ns`, `stable` และ edge detection (`pressed && prev == 0u`)
- **Speaker Notes:** ดูโฟลว์ครับ ทุกครั้งที่ค่าดิบเปลี่ยนเราจะรีเซ็ตนาฬิกา ต่อเมื่อนิ่งครบ 30 ms จึงยอมรับค่าใหม่และนับจำนวนครั้งเฉพาะตอนกดลง

---

### Slide 12 — Step 3 Code: Switch Input & 30 ms Software Debounce
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 3 Code: ตรวจจับปุ่มกดพร้อม Debounce 30 ms`
- **Code (13 บรรทัด):**
```c
uint64_t now = bsp_mono_ns();
uint32_t raw = has_btn ? bsp_buttons() : 0u;
if (raw != raw_prev) {
    raw_prev = raw;
    last_change_ns = now;
} else if ((now - last_change_ns) >= 30000000ULL && raw != stable) {
    uint32_t prev = stable;
    stable = raw;
    int pressed = (stable != 0u);
    if (pressed && prev == 0u) press_count++;
    ui_print(3, "State: %s", pressed ? "PRESSED" : "RELEASED");
    ui_print(4, "Count: %lu", (unsigned long)press_count);
}
```
- **Highlight:** `[2, 6, 10]`
- **Caption:** `วนตรวจทุก 10 ms ด้วย vTaskDelay(pdMS_TO_TICKS(10)) โดยตรวจขอบขาขึ้นไม่ให้นับซ้ำตอนกดค้าง`
- **สาระสำคัญ:** โค้ดแกนหลักจาก Step 3 ของ `LABSHEET.md` แบบครบทุกตัวแปรสำคัญ
- **Speaker Notes:** สังเกตบรรทัดที่ 6 ครับ เงื่อนไข 30000000ULL คือ 30 มิลลิวินาทีในหน่วยนาโนวินาที เมื่อผ่านเงื่อนไขนี้จึงอัปเดตจอและไฟ LED

---

### Slide 13 — Step 4 Theory: แนวคิด Callback Function (Detector vs Action)
- **Layout:** `statement`
- **Eyebrow:** `Step 4 · Callback Function Design`
- **Statement:** `Callback Function แยก "ตัวตรวจจับเหตุการณ์ (Detector)" ออกจาก "ผู้ตอบสนอง (Action)" ด้วย Function Pointer`
- **สาระสำคัญ:** เชื่อมจาก Step 3 ที่ทุกอย่างปนใน `while(1)` มาสู่ Step 4 ที่แยกหน้าที่ด้วย Callback
- **Speaker Notes:** ใน Step 3 โค้ดอ่านปุ่มกับโค้ดสั่ง LED ปนกันอยู่ใน while(1) ครับ พอเข้า Step 4 เราจะแยกสองส่วนนี้ออกจากกันด้วย Callback Function

---

### Slide 14 — Step 4 Theory: เส้นทางสัญญาณเมื่อใช้ Switch Callback
- **Layout:** `diagram` (`node_shape: "rect"`, `direction: "horizontal"`)
- **Title:** `Step 4 Theory: ลำดับการเรียก on_switch_event()`
- **Boxes:** `while(1) Poll` → `Debounce 30 ms` → `cb(pressed, count)` → `on_switch_event()`
- **Links:** `0>1:raw`, `1>2:Fire Callback`, `2>3:LED & ui_print`
- **Caption:** `app_main() เหลือแค่ poll_switch_with_callback(on_switch_event) ทำให้โค้ดสะอาดและนำกลับมาใช้ซ้ำได้`
- **สาระสำคัญ:** แสดง Sequence จาก `LABSHEET.md` Step 4 ระหว่าง `poll_switch_with_callback` กับ `on_switch_event`
- **Speaker Notes:** ตัว poll_switch_with_callback ไม่ต้องรู้เลยว่ากดปุ่มแล้วจะทำอะไร แค่เรียก cb(pressed, press_count) ส่งต่อให้ Action function จัดการ

---

### Slide 15 — Step 4 Code: Function Pointer & Switch Callback
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 4 Code: ประกาศและเรียกใช้ switch_callback_t`
- **Code (14 บรรทัด):**
```c
typedef void (*switch_callback_t)(int pressed, uint32_t press_count);

static void on_switch_event(int pressed, uint32_t press_count) {
    if (bsp_caps() & BOARD_CAP_LED) {
        bsp_led_rgb(0, pressed ? 50 : 0, pressed ? 30 : 0);
    }
    ui_print(3, "Callback: %s", pressed ? "PRESSED" : "RELEASED");
    ui_print(4, "Total   : %lu", (unsigned long)press_count);
}

/* ใน app_main while(1): */
poll_switch_with_callback(on_switch_event);
vTaskDelay(pdMS_TO_TICKS(10));
```
- **Highlight:** `[1, 3, 12]`
- **Caption:** `เปลี่ยนพฤติกรรมเมื่อกดปุ่มได้ทันทีโดยส่งฟังก์ชัน Callback ใหม่เข้าไปแทน ไม่ต้องแก้โค้ด Debounce`
- **สาระสำคัญ:** สอนไวยากรณ์ `typedef void (*switch_callback_t)(...)` และการส่งชื่อฟังก์ชันเป็นพารามิเตอร์
- **Speaker Notes:** บรรทัดแรกคือการประกาศชนิดของ Function Pointer จากนั้นใน app_main เราแค่ส่งชื่อฟังก์ชัน on_switch_event เข้าไปครับ

---

### Slide 16 — Step 5 Theory: 6-Axis IMU (`bsp_imu_read`)
- **Layout:** `icon_grid` (`reveal: "zoom"`)
- **Title:** `Step 5 Theory: ทำความเข้าใจ 6-Axis IMU Sensor`
- **Items (4 ช่อง):**
  1. `Activity` | **Accelerometer (3 แกน)** | วัดความเร่งเชิงเส้น `acc[0..2]` หน่วย `m/s²` (รวมแรงโน้มถ่วง `~9.81`)
  2. `RotateCw` | **Gyroscope (3 แกน)** | วัดอัตราการหมุนรอบแกน `gyro[0..2]` หน่วย `rad/s`
  3. `Timer` | **Sampling 50 Hz** | อ่านเซนเซอร์ทุก `20 ms` (`pdMS_TO_TICKS(20)`)
  4. `Monitor` | **UI Throttling** | พิมพ์ขึ้นจอทุก `100 ms` (`tick % 5`) เพื่อไม่ให้ตัวเลขกระพริบอ่านยาก
- **สาระสำคัญ:** อธิบายความหมายของค่า 6 แกนและเทคนิค UI Throttling (อ่านถี่ 50 Hz แต่แสดงผล 10 Hz)
- **Speaker Notes:** ใน Step 5 เราจะอ่านค่า IMU 6 แกนครับ เมื่อวางบอร์ดนิ่งบนโต๊ะ แกน Z ของความเร่งจะอ่านได้ประมาณ 9.81 m/s² ซึ่งเป็นแรงโน้มถ่วงโลก

---

### Slide 17 — Step 5 Theory: ค่าแรงโน้มถ่วงและขนาดเวกเตอร์ความเร่ง
- **Layout:** `equation`
- **Title:** `Step 5 Theory: ขนาดเวกเตอร์ความเร่งรวม (Magnitude)`
- **LaTeX:** `|a| = \sqrt{a_x^2 + a_y^2 + a_z^2} \approx 9.81\;\text{m/s}^2`
- **Caption:** `เมื่อบอร์ดอยู่นิ่งขนาดความเร่งรวมจะเท่ากับแรงโน้มถ่วง g — ถ้าเขย่าบอร์ดค่า |a| จะพุ่งสูงหรือต่ำกว่า 9.81 ทันที`
- **สาระสำคัญ:** ปูพื้นฐานคณิตศาสตร์ที่เชื่อมจาก Step 5 ไปสู่การตรวจจับแรงเขย่า (`delta = fabsf(mag - 9.81f)`) ใน Step 7
- **Speaker Notes:** สมการนี้สำคัญมากครับ เพราะไม่ว่าบอร์ดจะเอียงมุมไหน ถ้าวางนิ่ง ขนาดความเร่งรวมจะได้ราว 9.81 เสมอ พอเขย่าเมื่อไหร่ค่าจะแกว่งออกจาก 9.81 ทันที

---

### Slide 18 — Step 5 Code: อ่านค่า IMU ที่ 50 Hz พร้อม Throttle การพิมพ์
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 5 Code: อ่าน bsp_imu_read(acc, gyro) ทุก 20 ms`
- **Code (13 บรรทัด):**
```c
float acc[3] = {0}, gyro[3] = {0};
if (bsp_imu_read(acc, gyro) == 0) {
    if ((tick % 5u) == 0u) {
        ui_print(2, "ACC X:%+5.2f Y:%+5.2f Z:%+5.2f",
                 (double)acc[0], (double)acc[1], (double)acc[2]);
        ui_print(3, "GYR X:%+5.2f Y:%+5.2f Z:%+5.2f",
                 (double)gyro[0], (double)gyro[1], (double)gyro[2]);
    }
}
tick++;
vTaskDelay(pdMS_TO_TICKS(20)); /* 50 Hz */
```
- **Highlight:** `[2, 3, 11]`
- **Caption:** `อ่านเซนเซอร์เร็ว 50 Hz แต่อัปเดตจอ LCD ทุก 5 รอบ (100 ms) และ Serial ทุก 25 รอบ (500 ms)`
- **สาระสำคัญ:** โค้ดจริงจาก `LABSHEET.md` Step 5 แสดงการตรวจ `== 0` และการใช้ `tick % 5u`
- **Speaker Notes:** สังเกตการแยกความถี่ครับ ตัวเซนเซอร์อ่านทุก 20 ms แต่เราเลือกพิมพ์ขึ้นจอทุก 100 ms เพื่อให้ตามนุษย์อ่านตัวเลขทัน

---

### Slide 19 — Step 6 Theory: ทำไมต้องแยก Multi-Task & Queue?
- **Layout:** `two_column` (`reveal: "fade"`)
- **Title:** `Step 6 Theory: Single Loop vs Multi-Task + Queue`
- **Left (`Single while(1) + Global Var`):** ถ้าจอ LCD วาดช้าหรือ Logic หน่วงเวลา การอ่าน IMU จะเสียจังหวะ และการใช้ตัวแปร Global ข้าม Task เสี่ยงเกิด Race Condition
- **Right (`Multi-Task + FreeRTOS Queue`):** แยก `imu_task` (Priority 5) อ่านเซนเซอร์ตรงเวลา แล้วส่งสำเนา Struct ผ่าน `g_imu_q` ให้ `logic_task` (Priority 4) อย่างปลอดภัย
- **สาระสำคัญ:** อธิบายเหตุผลด้าน Real-Time Priority และ Thread Safety ของ FreeRTOS Queue
- **Speaker Notes:** เมื่อระบบเริ่มซับซ้อน เราไม่ควรเอาการอ่านเซนเซอร์มารอการวาดจอครับ จึงแยกออกเป็น 2 Task แล้วเชื่อมกันด้วย Queue

---

### Slide 20 — Step 6 Theory: รูปแบบ Producer → Queue → Consumer
- **Layout:** `diagram` (`node_shape: "data"`, `direction: "horizontal"`)
- **Title:** `Step 6 Theory: การสื่อสารระหว่าง imu_task และ logic_task`
- **Boxes:** `imu_task (Prio 5)` → `g_imu_q (FIFO 10 slots)` → `logic_task (Prio 4)`
- **Links:** `0>1:xQueueSend()`, `1>2:xQueueReceive()`
- **Caption:** `logic_task หลับรอที่ xQueueReceive(..., portMAX_DELAY) โดยใช้ CPU 0% จนกว่าจะมีข้อมูลเข้า`
- **สาระสำคัญ:** แสดง Architecture จริงของ Step 6 ที่มี `imu_task` ความสำคัญสูงกว่า `logic_task` และขนาด Queue 10 ช่อง
- **Speaker Notes:** ดูภาพครับ imu_task อยู่ฝั่ง Producer ความสำคัญระดับ 5 ส่วน logic_task อยู่ฝั่ง Consumer ความสำคัญระดับ 4 หลับรอข้อมูลจาก Queue แบบไม่กิน CPU

---

### Slide 21 — Step 6 Table: พารามิเตอร์ `xTaskCreate` และ Queue API
- **Layout:** `table`
- **Title:** `Step 6 Summary: API สร้าง Task และ Queue ใน ESP-IDF`
- **Columns:** `API`, `พารามิเตอร์สำคัญ`, `ค่าที่ใช้ใน Lab`
- **Rows:**
  - `xQueueCreate` | `(uxQueueLength, uxItemSize)` | `10, sizeof(imu_msg_t)`
  - `xTaskCreate (imu)` | `(fn, name, stack, arg, prio, handle)` | `"imu", 4096, Priority 5`
  - `xTaskCreate (logic)` | `(fn, name, stack, arg, prio, handle)` | `"logic", 4096, Priority 4`
  - `xQueueSend / Receive` | `(queue, &msg, timeout)` | `0 (non-block) / portMAX_DELAY`
- **Caption:** `บน ESP-IDF ขนาด Stack (4096) มีหน่วยเป็น bytes และ Priority สูงกว่าจะ Preempt งานที่ต่ำกว่าได้ทันที`
- **สาระสำคัญ:** ตารางอ้างอิงพารามิเตอร์จริงที่ใช้ใน Step 6 และ 7
- **Speaker Notes:** ตารางนี้สรุปค่าที่ต้องจำเวลาเขียน xTaskCreate และ xQueueCreate บน ESP-IDF ครับ

---

### Slide 22 — Step 6 Code: ส่งและรับข้อมูล IMU ผ่าน `g_imu_q`
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 6 Code: Multi-Tasking & FreeRTOS Queue`
- **Code (13 บรรทัด):**
```c
/* imu_task (Priority 5): */
if (bsp_imu_read(a, g) == 0) {
    imu_msg_t msg = { .acc = { a[0], a[1], a[2] }, .seq = ++seq };
    (void)xQueueSend(g_imu_q, &msg, 0);
}

/* logic_task (Priority 4): */
if (xQueueReceive(g_imu_q, &msg, portMAX_DELAY) == pdTRUE) {
    float mag = sqrtf(msg.acc[0]*msg.acc[0] + msg.acc[1]*msg.acc[1]
                    + msg.acc[2]*msg.acc[2]);
    ui_print(2, "Seq: %lu  |a|: %.2f", (unsigned long)msg.seq, (double)mag);
}
```
- **Highlight:** `[4, 8, 11]`
- **Caption:** `xQueueSend(..., 0) ไม่บล็อก imu_task แม้คิวเต็ม ส่วน logic_task ตื่นทันทีเมื่อมีข้อมูลเข้าคิว`
- **สาระสำคัญ:** โค้ดจริงจาก Step 6 แสดงการส่ง `imu_msg_t` พร้อมเลขลำดับ `seq` และการคำนวณ `|a|` ใน `logic_task`
- **Speaker Notes:** สังเกต timeout เป็น 0 ที่ฝั่งส่ง เพื่อให้ imu_task อ่านเซนเซอร์ตรงเวลา 50 Hz เสมอ แม้ฝั่งรับจะประมวลผลช้า

---

### Slide 23 — Step 7 Theory: สถาปัตยกรรม Event-Driven + Shake Alert
- **Layout:** `diagram` (`node_shape: "terminator"`, `direction: "horizontal"`)
- **Title:** `Step 7 Theory: Event-Driven Callback บน FreeRTOS`
- **Boxes:** `imu_task (50 Hz)` → `g_imu_q` → `logic_task (คำนวณ delta)` → `on_shake_alert()` → `LED Red & LCD`
- **Links:** `0>1:xQueueSend`, `1>2:xQueueReceive`, `2>3:delta > 3.5`, `3>4:bsp_led_rgb & ui_print`
- **Caption:** `เมื่อ | |a| - 9.81 | > 3.5 m/s² ระบบจะยิง Callback on_shake_alert() และหน่วง Cooldown ด้วย bsp_mono_ns()`
- **สาระสำคัญ:** ผสานทุกอย่างจาก Step 1–6 เข้าด้วยกัน: FreeRTOS Task + Queue + Threshold Detection + Callback Function + Cooldown
- **Speaker Notes:** ในขั้นที่ 7 ซึ่งเป็นขั้นสุดท้าย เรารวม Multi-tasking เข้ากับ Callback เมื่อค่า delta เกิน 3.5 m/s² ก็จะยิง on_shake_alert ทันที

---

### Slide 24 — Step 7 Theory: เกณฑ์ตรวจจับการเขย่าและ Cooldown
- **Layout:** `equation`
- **Title:** `Step 7 Theory: เงื่อนไขตรวจจับแรงเขย่า (Shake Delta)`
- **LaTeX:** `\Delta = \left|\, |a| - 9.81 \,\right| > 3.5\;\text{m/s}^2`
- **Caption:** `ใช้ค่าสัมบูรณ์ของผลต่างจากแรงโน้มถ่วงโลก (1g) เพื่อตรวจการเขย่าทุกทิศทาง พร้อม Cooldown 1 วินาทีก่อนกลับเป็นไฟเขียว`
- **สาระสำคัญ:** อธิบายสูตร `delta = fabsf(mag - 9.81f)` และเหตุผลที่มี `cooldown_until_ns` (ไม่ให้ไฟแดงกระพริบดับทันทีใน 20 ms)
- **Speaker Notes:** สูตรนี้วัดว่าความเร่งรวมเบี่ยงเบนจากแรงโน้มถ่วงโลกไปเกิน 3.5 m/s² หรือไม่ และมี Cooldown ค้างไฟแดงไว้สักครู่ให้ตามองเห็น

---

### Slide 25 — Step 7 Code: `on_shake_alert()` Callback & Cooldown
- **Layout:** `code` (`language: "cpp"`)
- **Title:** `Step 7 Code: เรียก Callback เมื่อตรวจพบแรงเขย่า`
- **Code (14 บรรทัด):**
```c
static void on_shake_alert(float delta, uint32_t alerts) {
    if (bsp_caps() & BOARD_CAP_LED) bsp_led_rgb(60, 0, 0);
    ui_print(5, "ALERT! Shake delta=%.2f", (double)delta);
    ui_print(6, "Alert Count: %lu", (unsigned long)alerts);
}

/* ภายใน logic_task เมื่อได้รับ msg จาก g_imu_q: */
float delta = fabsf(mag - 9.81f);
uint64_t now = bsp_mono_ns();
if (delta > 3.5f) {
    cooldown_until_ns = now + 1000000000ULL;
    on_shake_alert(delta, ++alert_count);
} else if (now >= cooldown_until_ns && (bsp_caps() & BOARD_CAP_LED)) {
    bsp_led_rgb(0, 15, 0); /* Normal green */
}
```
- **Highlight:** `[1, 9, 11]`
- **Caption:** `วางบอร์ดนิ่ง: LED สีเขียวอ่อน และ Delta ใกล้ 0.00 — เขย่าบอร์ด: LED แดง และ Alert Count เพิ่มขึ้น`
- **สาระสำคัญ:** โค้ดจริงจาก Step 7 ของ `LABSHEET.md` ที่แสดงทั้ง Callback, Threshold และ Cooldown 1 วินาที (`1000000000ULL`)
- **Speaker Notes:** ดูโค้ด Step 7 ครับ เมื่อเขย่าบอร์ด delta จะเกิน 3.5 ระบบจะตั้ง Cooldown 1 วินาทีและเรียก on_shake_alert เปลี่ยนไฟเป็นสีแดงและนับ Alert

---

### Slide 26 — สรุป API และ Pattern ทั้งหมดใน Lab
- **Layout:** `table`
- **Title:** `สรุป API และแนวคิดหลักตลอด 7 ขั้นตอน`
- **Columns:** `Step`, `API / กลไกหลัก`, `แนวคิดที่ได้รับ`
- **Rows:**
  - `Step 1` | `nvs_flash_init, bsp_init, ui_init, bsp_caps` | `เตรียมระบบและตรวจ Capability`
  - `Step 2` | `bsp_led_rgb, vTaskDelay, pdMS_TO_TICKS` | `Actuator และ Non-blocking Timing`
  - `Step 3` | `bsp_buttons, bsp_mono_ns (30 ms)` | `Software Debounce และ Edge Detection`
  - `Step 4` | `switch_callback_t, on_switch_event` | `แยก Detector ออกจาก Action`
  - `Step 5` | `bsp_imu_read(acc, gyro)` | `อ่าน 6-Axis IMU 50 Hz + UI Throttle`
  - `Step 6-7` | `xQueueCreate, xTaskCreate, on_shake_alert` | `Multi-Tasking + Queue + Event Callback`
- **Caption:** `จากพื้นฐานทั้ง 7 ขั้นตอนนี้ สามารถต่อยอดไปสู่ตัวอย่างที่ 01–20 ได้ทันที`
- **Speaker Notes:** ตารางนี้สรุปเส้นทางการเรียนรู้ทั้งหมดตั้งแต่ Step 1 จนถึง Step 7 เพื่อทบทวนก่อนทำแบบทดสอบครับ

---

### Slide 27 — แบบทดสอบความเข้าใจ (Quiz)
- **Layout:** `poll` (`poll_mode: "quiz"`, `correct: [1]`, `var_prefix: "quiz_rtos"`)
- **Title:** `Check for Understanding`
- **Question:** `ใน Step 6 หากต้องการให้ logic_task หยุดรอข้อมูลจาก imu_task โดยใช้ CPU 0% ควรใช้วิธีใด?`
- **Choices:**
  0. `วนลูป while(1) เช็กตัวแปร Global ตลอดเวลา`
  1. `ใช้ xQueueReceive(g_imu_q, &msg, portMAX_DELAY)`
  2. `ใช้ busy-wait หน่วงเวลาใน app_main()`
  3. `เรียก bsp_imu_read() ซ้ำใน ui_print()`
- **สาระสำคัญ:** ทดสอบความเข้าใจเรื่อง Blocked State และการใช้ FreeRTOS Queue แทน Global Polling
- **Speaker Notes:** ลองโหวตคำตอบข้อนี้กันดูครับ เพื่อเช็กว่าเข้าใจเรื่อง FreeRTOS Queue และ Blocked State ถูกต้องตรงกันไหม

---

### Slide 28 — สรุปและก้าวต่อไป (Next Steps)
- **Layout:** `bullets` (`reveal: "rise"`)
- **Title:** `สรุปและขั้นตอนถัดไป (Next Steps)`
- **Bullets:**
  - `เปิด LABSHEET.md และสลับโค้ดแต่ละ Step ลงใน main/main.c`
  - `คอมไพล์และแฟลชด้วย idf.py --preset ws28p build flash monitor`
  - `ทดลองปรับค่า Debounce 30 ms และเกณฑ์เขย่า 3.5 m/s² ด้วยตัวเอง`
  - `ต่อยอดสู่ Lab 01–20 (Audio, Voice KWS, Wi-Fi, ESP-NOW, RobotOS)`
- **Speaker Notes:** เมื่อเข้าใจทั้ง 7 ขั้นตอนนี้แล้ว ผู้เรียนสามารถเปิด LABSHEET.md เพื่อคอมไพล์และทดลองบนบอร์ด WS28P ได้เลยครับ
