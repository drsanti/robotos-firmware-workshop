# Repository and independent ESP-IDF project layout

```text
robotos-firmware-workshop/
  README.md
  GETTING-STARTED.md
  WORKSHOP.md
  AGENTS.md
  preview-firmware/v0.4.1/{ws28p,es3c28p}/
  sdk/{components,include,lib,ports}/
  models/{motion,speech}/
  projects/
    01-hello-display/
    02-basic-graphics/
    03-button-input/
    04-audio-generator/
    05-sound-and-music/
    06-touch-input/
    07-ui-widgets/
    08-dashboard/
    09-imu-monitor/
    10-spirit-level/
    11-microphone-monitor/
    12-freertos-multitasking/
    13-motion-ai-inference/
    14-motion-ai-callbacks/
    15-dynamic-motion-models/
    16-speech-ai-inference/
    17-speech-ai-callbacks/
    18-ai-smart-controller/
    19-publish-subscribe/
    20-ai-event-telemetry/
  tools/
  docs/
```

Each project:
```text
  CMakeLists.txt
  sdkconfig.defaults
  main/CMakeLists.txt
  main/main.c
  README.md
  .vscode/extensions.json
  .vscode/settings.json
```
Add verified board configuration presets, board-specific defaults, model assets and extra C/H files only as needed. Use supported ESP-IDF extension configuration mechanism for the pinned extension version; test selection in VS Code, not just CLI. Target esp32s3. No absolute machine paths or hardcoded COM ports. Separate build/config outputs per project and board to prevent stale configuration. Resolve shared SDK relative to CMAKE_CURRENT_LIST_DIR (../../sdk); models likewise relative to repository root. Independent projects mean no dependence on previous project builds, not duplicated SDK archives. Optional export can package a project with its dependencies for use outside the checkout.

README per project: objective, hardware, concept/diagram, readable source walkthrough, SDK APIs, exact VS Code build/flash/monitor steps, expected observable outputs, runtime experiments (no edits), troubleshooting. No starter/solution split, TODOs, empty or fake implementations. Keep main application logic concise and explicit, use English code comments, propagate errors, and provide sensible preconfigured defaults. Use safe ownership and bounded tasks/queues. Generated files are ignored, never manually required.
