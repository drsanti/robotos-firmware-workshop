# 05 — Sound & Music

**Learning guide:** [Source code walkthrough, engineering principles and knowledge check](SOURCE-CODE.md).

## 1. Project Overview

Use the ROBOTOS sound DSP chain (`rb_sfx_vco_t` + `rb_sfx_adsr_t`) to synthesize melodies and effects.

### Core Concepts & Theory

- **12-Tone Equal Temperament:** Musical notes map to frequencies via $f = 440 \cdot 2^{(n-69)/12}$ Hz, played sequentially with bounded durations and rests.
- **Non-Blocking Sequencer + Interrupt Stop:** A state-machine sequencer yields between notes and checks button events so a **Double Tap** immediately silences playback.
- **Duty Cycle & Speaker Protection:** Keeping amplitudes bounded and inserting clean silence frames prevents DC clicks and speaker distortion.

## 2. Learning Objectives

- Build a pull-model audio pipeline using `rb_sfx_stage_t` and `rb_sfx_chain()`.
- Shape notes with Attack-Decay-Sustain-Release (`rb_sfx_adsr_t`) envelopes.
- Trigger multi-note melodies and frequency-swept sound effects from touch buttons.

## 3. Supported Boards

- Both (`ws28p`, `es3c28p`)

## 4. Hardware Requirements

- USB-C data cable, WS28P or ES3C28P board with speaker.

## 5. Architecture Diagram

### Block Diagram

```
┌──────────────┐   touch ev    ┌───────────────┐   g_request     ┌──────────────┐
│  CST3xx      │ ────────────► │  2x2 FX Grid  │ ──────────────► │  synth_task  │
│  Touch       │               │ (Melody/Chime)│                 │ (VCO -> ADSR)│
└──────────────┘               └───────┬───────┘                 └──────┬───────┘
                                       │ flush                          │ PCM16
                                       ▼                                ▼
                               ┌───────────────┐                 ┌──────────────┐
                               │  ST7789 LCD   │                 │  Audio DAC   │
                               └───────────────┘                 └──────────────┘
```

### Sequence Diagram

```
Touch / UI       synth_task      rb_sfx VCO+ADSR     Audio DAC      ST7789 LCD
    |                |                   |               |              |
    |-- tap Laser -->|                   |               |              |
    |                |-- update status -------------------------------->|
    |                |-- gate ON ------->|               |              |
    |                |-- sweep + chain ->|               |              |
    |                |<- stereo PCM16 ---|               |              |
    |                |-- audio_write ------------------->|              |
    |                |-- gate OFF ------>|               |              |
```

## 6. Source Code Walkthrough

- `main/main.c` plays an 8-note welcome melody on boot and provides a 2x2 grid (`Melody`, `Chime`, `Laser`, `Alert`) using triangle, sine, and square VCO shapes with ADSR envelopes.

## 7. SDK API Explanation

- `rb_sfx_vco_init() / rb_sfx_vco_set_freq()`: Configures oscillator waveform and frequency.
- `rb_sfx_adsr_init() / rb_sfx_adsr_gate()`: Applies ADSR amplitude envelope to avoid clicks.
- `rb_sfx_chain()`: Evaluates an array of DSP stages per sample.

## 8. VS Code Build, Flash, and Monitor Instructions

1. Open **VS Code** (`File > Open Folder...`) and select `projects/05-sound-and-music/` (not the repository root).
2. Run **ESP-IDF: Select Project Configuration** and choose **`ws28p`** or **`es3c28p`**.
3. Select your serial port in the VS Code ESP-IDF status bar (target: `esp32s3`).
4. Click **ESP-IDF: Build** so the selected board configuration is used.
5. Click **ESP-IDF: Flash (UART)**, then **ESP-IDF: Monitor**.
6. Close the Monitor before flashing another project.

> No manual source edits, CMake arguments, or config-file edits are required.

### Command-Line Build, Flash, and Monitor (Windows & macOS/Linux)

**Windows (PowerShell — inside ESP-IDF PowerShell):**
```powershell
cd projects\05-sound-and-music
idf.py --preset ws28p build
idf.py --preset ws28p -p COM17 flash monitor
```
*(Replace `ws28p` with `es3c28p` and `COM17` with your actual COM port if using ES3C28P.)*

**macOS / Linux (bash / zsh — after sourcing ESP-IDF `export.sh`):**
```bash
cd projects/05-sound-and-music
idf.py --preset ws28p build
idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
```

## 9. Expected Hardware Behavior

Plays an 8-note melody on boot; tapping `Melody`, `Chime`, `Laser`, or `Alert` triggers distinct synthesized audio effects.

## 10. Runtime Experiments (No Source Edits)

- Compare the timbre of `Melody` (triangle), `Chime` (sine), and `Laser` (swept square wave).

## 11. Troubleshooting

- **Build cannot find SDK**: Keep `projects/05-sound-and-music/` inside the workshop repository so `../../sdk` resolves cleanly.
- **Serial port busy**: Close any running ESP-IDF Monitor, `host_event_monitor.py`, or RobotOS Studio connection before flashing.
- **Wrong board flashed**: Confirm your board SKU (`ws28p` vs `es3c28p`) before selecting the project configuration.
