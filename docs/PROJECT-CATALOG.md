# Project catalog — 20 independent ESP-IDF applications

Each folder contains a complete application and a source-code learning guide. Both = WS28P and ES3C28P, with capability-aware behavior. See [verification status](STATUS.md) for recorded acceptance results and [learning roadmap](LEARNING-ROADMAP.md) for direct guide links.

| Project directory | Board | Source walkthrough | Expected observation |
|---|---|---|---|
| `01-hello-display` | Both | Initialize BSP; render text and system version | LCD displays Hello ROBOTOS and version |
| `02-basic-graphics` | Both | Coordinates, RGB565, lines and shapes | Colorful static graphics |
| `03-button-input` | Both | Read supported button, debounce, edge count | Press/release and count on LCD |
| `04-audio-generator` | Both | PCM sine wave, sample rate, amplitude | Play a safe-volume tone, select frequency on device |
| `05-sound-and-music` | Both | SDK sound synthesis, sequence, timing | Play original melody/sound effects |
| `06-touch-input` | Both | Touch coordinates and events | Show touch position and release |
| `07-ui-widgets` | Both | Buttons, switch, slider and callbacks | Interactive widgets update state |
| `08-dashboard` | Both | Layout, gauge, history chart and slider | Slider controls visual values |
| `09-imu-monitor` | WS28P | Six-axis SI sensor acquisition and display | Move board and observe real values |
| `10-spirit-level` | WS28P | Conventional acceleration-based tilt calculation | Tilt bubble moves; explain limitations during dynamic motion |
| `11-microphone-monitor` | ES3C28P | PCM, peak, RMS, dBFS and waveform | Speak or clap; observe waveform and level |
| `12-freertos-multitasking` | Both | Periodic tasks, bounded queues, independent UI/audio owners | Concurrent sensor, display and audio activity |
| `13-motion-ai-inference` | WS28P | Approved trained IMU model; on-device classification | Display class, score and up to four score bars |
| `14-motion-ai-callbacks` | WS28P | Stable class callbacks and gesture rearm | Shake/lift play sound; circle changes LCD card |
| `15-dynamic-motion-models` | WS28P | Select trained 4-class and structural demo 2/3/5-class models via touch; roles and policies | Observe class lists, result/transition/recognition; safe model swap |
| `16-speech-ai-inference` | ES3C28P | Approved KWS model; microphone inference | Display recognized keyword and scores |
| `17-speech-ai-callbacks` | ES3C28P | Keyword events and stable class IDs | Active command-class keywords control harmless LCD/audio/RGB behavior |
| `18-ai-smart-controller` | Both | Board-specific AI + UI + state machine | Motion or speech controls a safe device demo |
| `19-publish-subscribe` | Both | Real ROBOTOS node, typed pub/sub and log | Host observes telemetry and sends a harmless command |
| `20-ai-event-telemetry` | Both | Canonical protobuf result events (0x2E) and host subscriber | Host decodes actual classification results |

Levels: 01–05 basic firmware; 06–08 embedded UI; 09–12 sensors and real-time; 13–18 Edge AI; 19–20 connected firmware. Preview firmware is a separate binary package, not project 21.

Project 15 must distinguish result/transition behavior from one-shot recognition; never treat a two-class softmax as reliable unknown rejection. Idle can be a background or activity class. Model class count and ordering are metadata-driven. Project 18 selects modality by actual board capability or explicit supported board configuration, not fake sensor data.
