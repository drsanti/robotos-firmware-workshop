# ESP-IDF board configuration handoff

## What went wrong

The board profiles were present in `.vscode/esp_idf_project_configuration.json`, but the installed ESP-IDF VS Code extension selects project configurations from `configurePresets` in `CMakePresets.json`. In project 01, that file only declared `default` and `production`, so those were the names shown by **ESP-IDF: Select Project Configuration**. The legacy file's `ws28p` and `es3c28p` entries did not populate this picker.

The picker itself was the right command; its available profiles were wrong for the board-selection instructions. The ESP-IDF documentation confirms that the preset `name` is used by this command: [Project configuration](https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/additionalfeatures/project-configuration.html).

## Fix applied

All 20 projects now have board-named entries in `CMakePresets.json`, matching the supported boards from each project's existing ESP-IDF profile:

- Each preset sets `BOARD` to the board SKU and `IDF_TARGET` to `esp32s3`.
- Each preset uses a relative, board-specific build directory (`build_<board>`). Keeping `binaryDir` relative avoids the ESP-IDF extension passing an unexpanded `${sourceDir}` into the build path.
- Each preset selects that board's `sdkconfig.<board>`. Projects without a checked-in board-specific sdkconfig use an isolated build sdkconfig and `sdkconfig.defaults`.
- Project READMEs now tell participants to run **ESP-IDF: Select Project Configuration** and choose one of the profiles supported by that project.

Single-board projects intentionally offer only their supported board. Both-board projects offer both `ws28p` and `es3c28p`.

## How to verify or troubleshoot

1. Open one project folder under `projects/` in VS Code, not the repository root.
2. Run **ESP-IDF: Select Project Configuration**.
3. Choose the supported board SKU. Both SKUs use the ESP-IDF target `esp32s3`; `ws28p` and `es3c28p` are project board profiles, not ESP-IDF chip targets.
4. If old profile names remain after changing presets, run **Developer: Reload Window** and open the picker again.
5. If the expected board is still missing, check that the project's `CMakePresets.json` has a `configurePresets` entry with that exact `name`, and check for duplicate preset names in `CMakeUserPresets.json`.

If CMake reports a path containing the literal `${sourceDir}`, check that `binaryDir` is relative (for example, `build_ws28p`) and run **ESP-IDF: Build**. Do not rely on a bare `idf.py build` command to apply the VS Code-selected profile.

Do not use **CMake: Select Configure Preset** or **ESP-IDF: Set Espressif Device Target** to select the ROBOTOS board profile. Build with the ESP-IDF extension after selecting the profile so its `BOARD`, sdkconfig, and build directory are applied together.

## Validation evidence

- Parsed all 20 `CMakePresets.json` files and checked that profile names match each project's existing supported-board metadata, target values, board-specific output directories, and sdkconfig inputs.
- Confirmed the user can see and select the board profile in project 01 after reloading VS Code.
- Interactive picker verification for every other project has not been recorded here.

## Command-Line Usage (Windows & macOS)

Command-line users can build, flash, and monitor any project directly with `idf.py --preset <board>` (instead of bare `idf.py build`) so `CMakePresets.json` applies `BOARD`, `IDF_TARGET=esp32s3`, `binaryDir`, and `sdkconfig.<board>`.

- **Windows (PowerShell)**:
  ```powershell
  . "D:\dev\esp\v6.1\esp-idf\export.ps1"
  cd projects\01-hello-display
  idf.py --preset ws28p build
  idf.py --preset ws28p -p COM17 flash monitor
  ```
- **macOS (zsh / bash)**:
  ```bash
  source "$HOME/esp/v6.1/esp-idf/export.sh"
  cd projects/01-hello-display
  idf.py --preset ws28p build
  idf.py --preset ws28p -p /dev/cu.usbmodem* flash monitor
  ```

Use `--preset es3c28p` for ES3C28P boards (and for microphone/speech-only projects `11`, `16`, and `17`). If switching ESP-IDF paths causes `CMake Error: The source ... does not match the source ... used to generate cache`, remove the stale `build_<board>` directory and re-run `idf.py --preset <board> build`.
