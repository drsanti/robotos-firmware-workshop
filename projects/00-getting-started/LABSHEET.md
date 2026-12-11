# Lab Sheet 00 — Getting Started (Live Coding Step-by-Step)

คู่มือนี้ออกแบบสำหรับการสอนสดแบบ **Copy → Paste → Compile → Run → อธิบายทีละบรรทัด** สำหรับผู้เริ่มต้น (Beginner)
โดยแยกโค้ดวาดหน้าจอทั้งหมดไว้ใน [ui_plain.h](main/ui_plain.h) และ [ui_plain.c](main/ui_plain.c) แล้ว

ดังนั้นใน `main/main.c` จะมีเฉพาะ **System Init, Sensor, Actuator, Logic, Callback Function และ FreeRTOS** เท่านั้น

---

## วิธีใช้งานระหว่างสอน (Instructor Workflow)

1. เปิดโฟลเดอร์ `projects/00-getting-started/` ใน VS Code (หรือใช้ Terminal)
2. เลือก Board Profile เป็น **`ws28p`** (บอร์ดที่มี Switch + IMU + RGB LED)
3. ในแต่ละ Step ให้ **Copy โค้ดทั้งบล็อก** ไปวางทับไฟล์ `main/main.c`
4. รัน Build & Flash (`idf.py --preset ws28p -p COM17 flash monitor` หรือกดปุ่มใน VS Code)
5. อธิบายโค้ดทีละบรรทัด และสังเกตผลบน **หน้าจอ LCD (10 บรรทัด)**, **RGB LED**, และ **Serial Monitor**

---

## ภาพรวมการออกแบบ (Architecture Progression)

```
┌──────────────┐   Step 3-4    ┌──────────────┐   Step 5-6    ┌──────────────┐
│ Step 1-2     │ ────────────► │ Switch +     │ ────────────► │ IMU+FreeRTOS │
│ Init & LED   │               │ Callback Fn  │               │ Task & Queue │
└──────────────┘               └──────────────┘               └──────────────┘
```

---

## Step 1 — System Initialize & Board Info

### กระบวนการคิดออกแบบ (Design Thinking)
ก่อนจะอ่าน Sensor หรือสั่งงาน Actuator เราต้องปลุกฮาร์ดแวร์และตรวจสอบก่อนว่าบอร์ดที่รันอยู่มีความสามารถอะไรบ้าง (`bsp_caps()`) เพื่อไม่ให้โค้ดพังหากนำไปรันบนบอร์ดรุ่นอื่น

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    const char *board = bsp_hw_model();
    uint32_t caps = bsp_caps();

    ui_print(0, "=== 00 Getting Started ===");
    ui_print(1, "Step 1: System Ready");
    ui_print(2, "Board: %s", board);
    ui_print(3, "IMU:%d MIC:%d BTN:%d LED:%d",
             (caps & BOARD_CAP_IMU) ? 1 : 0,
             (caps & BOARD_CAP_MIC) ? 1 : 0,
             (caps & BOARD_CAP_BTN) ? 1 : 0,
             (caps & BOARD_CAP_LED) ? 1 : 0);

    printf("System Ready: board=%s caps=0x%lx\n", board, (unsigned long)caps);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

### คำอธิบายทีละบรรทัด
- `nvs_flash_init();`: เตรียมหน่วยความจำถาวร (Non-Volatile Storage) ของ ESP32-S3
- `bsp_init();`: เริ่มต้น Board Support Package (Clock, GPIO, I2C, SPI, Display)
- `ui_init();`: เตรียมจอ 320x240 สำหรับพิมพ์ข้อความ 10 บรรทัด (ซ่อนโค้ดกราฟิกไว้ใน `ui_plain.c`)
- `bsp_hw_model()` & `bsp_caps()`: ถามชื่อบอร์ดและ Bitmask ความสามารถ (เช่น `BOARD_CAP_IMU`, `BOARD_CAP_BTN`)
- `vTaskDelay(pdMS_TO_TICKS(1000));`: คืน CPU ให้ FreeRTOS พัก 1000 ms (ห้ามใช้ `while(1){}` เปล่าๆ เพราะจะกิน CPU 100% จน Watchdog รีเซ็ตบอร์ด)

### ผลลัพธ์ที่ควรเห็น
- จอ LCD แสดง `Step 1: System Ready`, `Board: ws28p`, และ `IMU:1 MIC:0 BTN:1 LED:1`

---

## Step 2 — Actuator Control & FreeRTOS Timing (`bsp_led_rgb`)

### กระบวนการคิดออกแบบ
การสั่งงาน **Actuator** (ในที่นี้คือ RGB LED) ต้องควบคู่กับการหน่วงเวลาอย่างถูกวิธีใน FreeRTOS ด้วย `vTaskDelay()` เพื่อให้ Task อื่นๆ ของระบบยังทำงานต่อได้

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    ui_print(0, "=== Step 2: Actuator (LED) ===");
    uint32_t tick = 0;

    while (1) {
        int phase = (int)(tick % 3);
        uint8_t r = (phase == 0) ? 40 : 0;
        uint8_t g = (phase == 1) ? 40 : 0;
        uint8_t b = (phase == 2) ? 40 : 0;

        if (bsp_caps() & BOARD_CAP_LED) {
            bsp_led_rgb(r, g, b);
        }

        ui_print(2, "Tick : %lu", (unsigned long)tick);
        ui_print(3, "Color: R=%u G=%u B=%u", r, g, b);
        printf("LED tick=%lu rgb=(%u,%u,%u)\n", (unsigned long)tick, r, g, b);

        tick++;
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

### คำอธิบายทีละบรรทัด
- `bsp_led_rgb(r, g, b);`: สั่งสี RGB LED (ค่า `0..255` ใช้ `40` เพื่อไม่ให้สว่างแสบตา)
- `if (bsp_caps() & BOARD_CAP_LED)`: ตรวจสอบก่อนสั่งงานเสมอ (Defensive Programming)
- `vTaskDelay(pdMS_TO_TICKS(500));`: หน่วงเวลา 0.5 วินาทีโดยปล่อย CPU ให้ FreeRTOS scheduler

### ผลลัพธ์ที่ควรเห็น
- LED บนบอร์ดสลับสี แดง → เขียว → น้ำเงิน ทุก 0.5 วินาที พร้อมอัปเดตตัวเลขบนจอ LCD

---

## Step 3 — Switch Input & 30 ms Software Debounce

### กระบวนการคิดออกแบบ
ปุ่มกดจริง (Mechanical Switch) จะมีการกระเด้งของหน้าสัมผัส (Contact Bounce) ในช่วง 5–20 ms แรก หากอ่านตรงๆ 1 ครั้งอาจนับเป็นกดหลายครั้ง จึงต้องเพิ่ม **Software Debounce 30 ms** โดยใช้ตัวจับเวลา `bsp_mono_ns()`

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    const int has_btn = (bsp_caps() & BOARD_CAP_BTN) != 0;
    uint32_t raw_prev = 0, stable = 0, press_count = 0;
    uint64_t last_change_ns = bsp_mono_ns();

    ui_print(0, "=== Step 3: Switch Input ===");
    ui_print(1, "Press button on board...");
    ui_print(3, "State: RELEASED");
    ui_print(4, "Count: 0");

    while (1) {
        uint64_t now = bsp_mono_ns();
        uint32_t raw = has_btn ? bsp_buttons() : 0u;

        if (raw != raw_prev) {
            raw_prev = raw;
            last_change_ns = now;
        } else if ((now - last_change_ns) >= 30000000ULL && raw != stable) {
            uint32_t prev = stable;
            stable = raw;
            int pressed = (stable != 0u);

            if (pressed && prev == 0u) {
                press_count++;
            }
            if (bsp_caps() & BOARD_CAP_LED) {
                bsp_led_rgb(0, pressed ? 50 : 0, 0);
            }
            ui_print(3, "State: %s", pressed ? "PRESSED" : "RELEASED");
            ui_print(4, "Count: %lu", (unsigned long)press_count);
            printf("BTN state=%s count=%lu\n",
                   pressed ? "PRESSED" : "RELEASED", (unsigned long)press_count);
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

### คำอธิบายทีละบรรทัด
- `bsp_buttons()`: อ่าน bitmask ของปุ่มกดจริงบนบอร์ด (`!= 0` แปลว่ากำลังถูกกด)
- `bsp_mono_ns()`: อ่านเวลา Monotonic หน่วยนาโนวินาที (`30000000ULL` = 30 ms)
- `if (raw != raw_prev)`: ถ้าค่าดิบเปลี่ยน ให้รีเซ็ตเวลาจับใหม่ จนกว่าจะนิ่งครบ 30 ms จึงยอมรับว่าเป็นค่าจริง (`stable`)

### ผลลัพธ์ที่ควรเห็น
- กดปุ่ม: จอขึ้น `State: PRESSED`, `Count` เพิ่มทีละ 1, LED ติดสีเขียว; ปล่อยปุ่ม: ขึ้น `RELEASED`, LED ดับ

---

## Step 4 — Callback Function สำหรับ Switch Event

### กระบวนการคิดออกแบบ
ใน Step 3 โค้ดอ่านปุ่มและโค้ดสั่ง LED/จอ ปนกันอยู่ใน `while(1)` หากมีหลายฟีเจอร์โค้ดจะพันกัน
เราจึงใช้ **Callback Function** เพื่อแยก *"ส่วนตรวจจับเหตุการณ์ (Detector)"* ออกจาก *"ส่วนตอบสนอง (Action)"*

### Sequence Diagram

```
while(1) Poll     Debounce Logic     on_switch_event()     LED & LCD
     |                  |                    |                 |
     |-- raw button --->|                    |                 |
     |                  |-- 30ms stable ---->|                 |
     |                  |                    |-- bsp_led_rgb ->|
     |                  |                    |-- ui_print() -->|
```

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

/* 1. Define callback signature */
typedef void (*switch_callback_t)(int pressed, uint32_t press_count);

/* 2. Action function (called when event happens) */
static void on_switch_event(int pressed, uint32_t press_count) {
    if (bsp_caps() & BOARD_CAP_LED) {
        bsp_led_rgb(0, pressed ? 50 : 0, pressed ? 30 : 0);
    }
    ui_print(3, "Callback: %s", pressed ? "PRESSED" : "RELEASED");
    ui_print(4, "Total   : %lu", (unsigned long)press_count);
    printf("[CALLBACK] pressed=%d count=%lu\n", pressed, (unsigned long)press_count);
}

/* 3. Reusable polling + debounce helper */
static void poll_switch_with_callback(switch_callback_t cb) {
    static uint32_t raw_prev = 0, stable = 0, press_count = 0;
    static uint64_t last_change_ns = 0;

    uint64_t now = bsp_mono_ns();
    uint32_t raw = (bsp_caps() & BOARD_CAP_BTN) ? bsp_buttons() : 0u;

    if (raw != raw_prev) {
        raw_prev = raw;
        last_change_ns = now;
    } else if ((now - last_change_ns) >= 30000000ULL && raw != stable) {
        uint32_t prev = stable;
        stable = raw;
        int pressed = (stable != 0u);
        if (pressed && prev == 0u) press_count++;
        if (cb) cb(pressed, press_count); /* Fire callback */
    }
}

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    ui_print(0, "=== Step 4: Switch Callback ===");
    ui_print(1, "Press button to fire callback");

    while (1) {
        poll_switch_with_callback(on_switch_event);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

### คำอธิบายทีละบรรทัด
- `typedef void (*switch_callback_t)(int pressed, uint32_t press_count);`: ประกาศชนิดของ Function Pointer ที่จะส่งเข้าไป
- `on_switch_event(...)`: ฟังก์ชันปลายทางที่สนใจเฉพาะ *เมื่อปุ่มเปลี่ยนสถานะแล้วจะทำอะไร*
- `if (cb) cb(pressed, press_count);`: เรียก Callback ทันทีที่ผ่าน Debounce 30 ms โดย `app_main` สั้นลงเหลือแค่ 3 บรรทัด

### ผลลัพธ์ที่ควรเห็น
- พฤติกรรมเหมือน Step 3 แต่โครงสร้างโค้ดแยก **Detector** กับ **Action** ออกจากกันชัดเจน

---

## Step 5 — อ่านค่า Sensor 6-Axis IMU (`bsp_imu_read`)

### กระบวนการคิดออกแบบ
ขั้นนี้เราจะอ่านค่าจาก **6-Axis IMU** (Accelerometer หน่วย `m/s^2` และ Gyroscope หน่วย `rad/s`) ที่ความถี่ 50 Hz (ทุก 20 ms) แล้วพิมพ์เป็นข้อความธรรมดาเพื่อสังเกตค่าจริงของแรงโน้มถ่วง (`~9.81 m/s^2` บนแกน Z เมื่อวางนิ่ง)

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    ui_print(0, "=== Step 5: 6-Axis IMU ===");

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        ui_print(2, "No IMU on this board (use ws28p)");
        return;
    }

    uint32_t tick = 0;
    while (1) {
        float acc[3] = {0}, gyro[3] = {0};
        if (bsp_imu_read(acc, gyro) == 0) {
            if ((tick % 5u) == 0u) {
                ui_print(2, "ACC X:%+5.2f Y:%+5.2f Z:%+5.2f",
                         (double)acc[0], (double)acc[1], (double)acc[2]);
                ui_print(3, "GYR X:%+5.2f Y:%+5.2f Z:%+5.2f",
                         (double)gyro[0], (double)gyro[1], (double)gyro[2]);
            }
            if ((tick % 25u) == 0u) {
                printf("IMU acc=[%.2f, %.2f, %.2f] gyro=[%.2f, %.2f, %.2f]\n",
                       (double)acc[0], (double)acc[1], (double)acc[2],
                       (double)gyro[0], (double)gyro[1], (double)gyro[2]);
            }
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20)); /* 50 Hz */
    }
}
```

### คำอธิบายทีละบรรทัด
- `bsp_imu_read(acc, gyro)`: อ่านความเร่ง 3 แกน (`acc[0..2]`) และอัตราการหมุน 3 แกน (`gyro[0..2]`)
- `(tick % 5u) == 0u`: อ่าน Sensor ที่ 50 Hz (20 ms) แต่พิมพ์ขึ้นจอทุก 100 ms เพื่อไม่ให้ตัวเลขกระพริบอ่านยาก
- วางบอร์ดราบบนโต๊ะ: ค่า `ACC Z` จะอยู่ที่ประมาณ `+9.8` หรือ `-9.8 m/s^2` (แรงโน้มถ่วงโลก)

---

## Step 6 — FreeRTOS Multi-Tasking & Queue

### กระบวนการคิดออกแบบ
เมื่อระบบโตขึ้น เราไม่ควรให้ `app_main` ทำทั้งอ่าน Sensor และแสดงผลในลูปเดียว เพราะถ้าการอัปเดตจอใช้เวลานาน การอ่าน Sensor 50 Hz จะเพี้ยน
เราจึงแยกเป็น **2 Tasks** และส่งข้อมูลผ่าน **FreeRTOS Queue** (กฎ **Single-Owner**: 1 ฮาร์ดแวร์ = 1 Task เจ้าของ)

### Block Diagram

```
┌──────────────┐   xQueueSend    ┌──────────────┐   ui_print()  ┌──────────────┐
│  imu_task    │ ──────────────► │   g_imu_q    │ ────────────► │  logic_task  │
│ (50 Hz Read) │                 │  (10 slots)  │               │ (LCD + LED)  │
└──────────────┘                 └──────────────┘               └──────────────┘
```

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

typedef struct {
    float acc[3];
    float gyro[3];
    uint32_t seq;
} imu_msg_t;

static QueueHandle_t g_imu_q = NULL;

/* Producer Task: owns IMU hardware only */
static void imu_task(void *arg) {
    (void)arg;
    uint32_t seq = 0;
    while (1) {
        imu_msg_t msg = {0};
        if (bsp_imu_read(msg.acc, msg.gyro) == 0) {
            msg.seq = ++seq;
            (void)xQueueSend(g_imu_q, &msg, 0); /* Non-blocking send */
        }
        vTaskDelay(pdMS_TO_TICKS(20)); /* 50 Hz */
    }
}

/* Consumer Task: owns Logic & UI */
static void logic_task(void *arg) {
    (void)arg;
    imu_msg_t msg = {0};
    while (1) {
        if (xQueueReceive(g_imu_q, &msg, portMAX_DELAY) == pdTRUE) {
            if ((msg.seq % 5u) == 0u) {
                ui_print(2, "Seq: %lu", (unsigned long)msg.seq);
                ui_print(3, "ACC: %+5.2f %+5.2f %+5.2f",
                         (double)msg.acc[0], (double)msg.acc[1], (double)msg.acc[2]);
                ui_print(4, "GYR: %+5.2f %+5.2f %+5.2f",
                         (double)msg.gyro[0], (double)msg.gyro[1], (double)msg.gyro[2]);
            }
        }
    }
}

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    ui_print(0, "=== Step 6: FreeRTOS Queue ===");
    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        ui_print(2, "No IMU on this board (use ws28p)");
        return;
    }

    g_imu_q = xQueueCreate(10, sizeof(imu_msg_t));
    xTaskCreate(logic_task, "logic", 4096, NULL, 4, NULL);
    xTaskCreate(imu_task,   "imu",   4096, NULL, 5, NULL);
}
```

### คำอธิบายทีละบรรทัด
- `xQueueCreate(10, sizeof(imu_msg_t))`: สร้างคิวขนาด 10 ช่องสำหรับส่ง struct `imu_msg_t` ข้าม Task อย่างปลอดภัย
- `xQueueSend(g_imu_q, &msg, 0)`: ส่งข้อมูลแบบไม่รอ (`0`) เพื่อไม่ให้ `imu_task` เสียจังหวะ 50 Hz
- `xQueueReceive(g_imu_q, &msg, portMAX_DELAY)`: `logic_task` จะหลับรอจนกว่าจะมีข้อมูลเข้าคิว (ไม่กิน CPU เปล่า)
- Priority `imu_task = 5` สูงกว่า `logic_task = 4` เพื่อให้การอ่าน Sensor ตรงเวลาเสมอ

---

## Step 7 — Event-Driven Callback บน FreeRTOS (Shake Alert)

### กระบวนการคิดออกแบบ
ขั้นสุดท้าย เรานำ **Multi-threading + Queue (Step 6)** มารวมกับ **Callback Function (Step 4)**:
ให้ `logic_task` คำนวณขนาดความเร่งสุทธิ ($\sqrt{a_x^2 + a_y^2 + a_z^2}$) เทียบกับแรงโน้มถ่วง ($9.81\text{ m/s}^2$) และยิง Callback `on_shake_alert()` เฉพาะเมื่อเกิดการเขย่าแรงเกิน Threshold เท่านั้น

### Sequence Diagram

```
imu_task         g_imu_q         logic_task       on_shake_alert()     LED & LCD
   |                |                |                   |                 |
   |-- send(msg) -->|                |                   |                 |
   |                |-- receive() -->|                   |                 |
   |                |                |-- shake event --->|                 |
   |                |                |                   |-- LED Red ----->|
   |                |                |                   |-- ui_print() -->|
```

### โค้ดสำหรับ `main/main.c` (Copy & Paste)

```c
#include <math.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

typedef struct {
    float acc[3];
    uint32_t seq;
} imu_msg_t;

typedef void (*alert_cb_t)(float delta_g, uint32_t alerts);

static QueueHandle_t g_imu_q = NULL;
static alert_cb_t    g_on_alert = NULL;

static void on_shake_alert(float delta, uint32_t alerts) {
    if (bsp_caps() & BOARD_CAP_LED) {
        bsp_led_rgb(60, 0, 0); /* Red alert */
    }
    ui_print(5, "ALERT! Shake delta=%.2f", (double)delta);
    ui_print(6, "Alert Count: %lu", (unsigned long)alerts);
    printf("[EVENT] SHAKE ALERT delta=%.2f count=%lu\n",
           (double)delta, (unsigned long)alerts);
}

static void imu_task(void *arg) {
    (void)arg;
    uint32_t seq = 0;
    while (1) {
        float a[3] = {0}, g[3] = {0};
        if (bsp_imu_read(a, g) == 0) {
            imu_msg_t msg = { .acc = { a[0], a[1], a[2] }, .seq = ++seq };
            (void)xQueueSend(g_imu_q, &msg, 0);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void logic_task(void *arg) {
    (void)arg;
    imu_msg_t msg = {0};
    uint32_t alerts = 0;
    uint64_t cooldown_until_ns = 0;

    while (1) {
        if (xQueueReceive(g_imu_q, &msg, portMAX_DELAY) == pdTRUE) {
            float mag = sqrtf(msg.acc[0] * msg.acc[0] +
                              msg.acc[1] * msg.acc[1] +
                              msg.acc[2] * msg.acc[2]);
            float delta = fabsf(mag - 9.81f);
            uint64_t now = bsp_mono_ns();

            if (delta > 4.5f && now >= cooldown_until_ns) {
                alerts++;
                cooldown_until_ns = now + 800000000ULL; /* 800 ms cooldown */
                if (g_on_alert) g_on_alert(delta, alerts);
            } else if (now >= cooldown_until_ns && (bsp_caps() & BOARD_CAP_LED)) {
                bsp_led_rgb(0, 15, 0); /* Normal green */
            }

            if ((msg.seq % 10u) == 0u) {
                ui_print(2, "Seq  : %lu", (unsigned long)msg.seq);
                ui_print(3, "Delta: %.2f m/s2", (double)delta);
            }
        }
    }
}

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    ui_print(0, "=== Step 7: Event Callback ===");
    ui_print(1, "Shake board to trigger event");

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        ui_print(2, "No IMU on this board (use ws28p)");
        return;
    }

    g_on_alert = on_shake_alert;
    g_imu_q = xQueueCreate(10, sizeof(imu_msg_t));
    xTaskCreate(logic_task, "logic", 4096, NULL, 4, NULL);
    xTaskCreate(imu_task,   "imu",   4096, NULL, 5, NULL);
}
```

### คำอธิบายทีละบรรทัด
- `sqrtf(...)` & `fabsf(mag - 9.81f)`: วัดแรงสั่นสะเทือนโดยไม่ขึ้นกับทิศทางการเอียงบอร์ด
- `cooldown_until_ns = now + 800000000ULL`: ป้องกัน Callback ยิงซ้ำถี่เกินไปในช่วง 800 ms
- `if (g_on_alert) g_on_alert(delta, alerts);`: ยิง Event Callback เฉพาะตอนเกิดการเขย่าจริง

### ผลลัพธ์ที่ควรเห็น
- วางบอร์ดนิ่ง: LED สีเขียวอ่อน, `Delta` ใกล้ `0.00`
- เขย่าบอร์ด: LED เปลี่ยนเป็นสีแดง, จอ LCD แสดง `ALERT! Shake delta=...` และตัวนับ `Alert Count` เพิ่มขึ้น
