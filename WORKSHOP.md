# Guided Firmware Exploration — 180 minutes

Learning loop: Open → instructor explains source → Build → Flash → Monitor/observe. No participant coding, TODOs, file creation or manual file edits. Use complete applications; runtime interaction through board buttons/touch is encouraged.

| Time | Minutes | WS28P | ES3C28P |
|---|---:|---|---|
| 00:00–00:20 | 20 | Preview v0.4.1, peripheral check | Same, microphone track |
| 00:20–00:40 | 20 | 01 Hello Display; 02 demo if time | Same |
| 00:40–01:00 | 20 | 03 Button and 04 Audio | Same |
| 01:00–01:20 | 20 | 07 Widgets; 08 instructor demo | Same |
| 01:20–01:30 | 10 | Break | Break |
| 01:30–01:50 | 20 | 09 IMU; 10 instructor demo | 11 Microphone |
| 01:50–02:05 | 15 | 12 FreeRTOS (instructor demo if needed) | Same |
| 02:05–02:25 | 20 | 13 Motion inference | 16 Speech inference |
| 02:25–02:45 | 20 | 14 Motion callbacks | 17 Speech callbacks |
| 02:45–03:00 | 15 | 18 Smart controller; connectivity demo | Same |

Prioritize actual participant builds for 01,03,04,09 or 11,13 or 16,14 or 17. Other projects are instructor demonstrations or optional self-study. Do not force all 20 builds in class. Preflight tools and cold-build timing before class; adjust demo selection based on measured timing, keeping AI callbacks central.

Instructor explains architecture, public API, data ownership, error handling and how developers map AI outputs to behavior. Compare conventional threshold/tilt logic with trained recognition. Demonstrate diverse classes and no-background caveats; recognition is not a safety interlock. Each cohort is independent of other ROBOTOS workshops.
