# Getting started (planned participant workflow)

**Not ready for classroom use until a verified distribution is published.** No source edits or manually created files are required.

1. Before class, install the supported ESP-IDF toolchain (candidate: 6.1.0), VS Code and Espressif ESP-IDF extension. Follow the official [ESP-IDF extension documentation](https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/).
2. Download the complete verified workshop distribution or clone this repository after its participant release is ready. Keep the folder layout intact.
3. Connect the board with a data-capable USB cable. Identify its model and serial port. Close other serial owners.
4. Use the supplied preview tool to select the correct board, validate manifest and flash the approved preview image. Never erase NVS by default. Test the available peripherals.
5. In VS Code choose File > Open Folder and select the individual folder under projects, not the repository root. Select the supported board configuration and serial port through ESP-IDF extension UI. Target ESP32-S3.
6. Follow the instructor's walkthrough of main/main.c and related public API. Use ESP-IDF Build, Flash and Monitor commands. Observe the LCD, input, audio and sensor output; no edits required.
7. Close the monitor before opening another project or flashing. Repeat with the next independent project.

Automatically generated build files, sdkconfig and extension state are normal; no participant should be asked to manually edit or create any configuration/source file. Pre-class environment setup and build checks are required; exact platform-specific steps will be verified before release.

Recovery: use the matched approved preview image and documented non-destructive procedure. Never flash a different board's image. Escalate partition incompatibility or data-erasing recovery to the instructor.
