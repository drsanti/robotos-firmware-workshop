# Troubleshooting: IDE (`clangd`) Warnings & Errors

This document records common IDE diagnostic issues in `00-getting-started` and how to resolve them.

---

## 1. IDE errors or warnings on `#include` lines in `main/header.h`

### Problem
Opening `main/header.h` shows red or yellow squiggles on lines 3–8 (`#include "bsp.h"`, `#include "freertos/FreeRTOS.h"`, `#include "ui_plain.h"`, etc.) even though the project builds cleanly with ESP-IDF.

### Cause
- `.clangd` contained hardcoded Windows toolchain `-isystem` paths (`C:/Espressif/...`) and `CompilationDatabase: build_es3c28p`.
- A `CompilationDatabase` entry in `.clangd` overrides `--compile-commands-dir` in `.vscode/settings.json` (for example, `build_ws28p`), causing `clangd` to look in a missing build directory and fail to resolve project/ESP-IDF headers.
- Because `main/header.h` is an umbrella header included by `main/main.c`, `clangd` may also warn about unused includes in `header.h`.

### Solution
Remove the hardcoded Windows `-isystem` paths and board-specific `CompilationDatabase` line from `.clangd` so `clangd` uses the active build directory configured in `.vscode/settings.json`.

If you want to ignore all IDE diagnostics in the project, add `Diagnostics: Suppress: '*'` to `.clangd` (or use `UnusedIncludes: None` if you still want real syntax/type errors in `main/main.c`).

---

## 2. `Unknown argument` (`clang(drv_unknown_argument)`) errors

### Problem
After commenting out `CompileFlags` in `.clangd`, `main/header.h` (and other files) report driver errors even with `Diagnostics: Suppress: '*'` set:

```text
Unknown argument: '-mdisable-hardware-atomics' clang(drv_unknown_argument)
Unknown argument: '-fno-shrink-wrap' clang(drv_unknown_argument)
Unknown argument: '-fstrict-volatile-bitfields' clang(drv_unknown_argument)
Unknown argument: '-fno-tree-switch-conversion' clang(drv_unknown_argument)
Unknown argument: '-fzero-init-padding-bits=all' clang(drv_unknown_argument)
```

### Cause
ESP-IDF compiles with GCC and writes GCC-specific `-f*` and `-m*` flags into `compile_commands.json`. `clangd` rejects these flags at the compiler driver stage (`drv_unknown_argument`), which bypasses `Diagnostics: Suppress`.

### Solution
Keep `CompileFlags: Remove: [-f*, -m*]` in `.clangd` so `clangd` strips unsupported GCC flags before analyzing files:

```yaml
CompileFlags:
  Remove: [-f*, -m*]

Diagnostics:
  Suppress: '*'
```

*(Optional: to keep real C errors visible in `main/main.c` while ignoring warnings only in `main/header.h`, scope the suppression using `If: PathMatch: main/header\.h`.)*

### Apply the change
After saving `.clangd`, restart the language server:
1. Open the Command Palette (`Cmd+Shift+P` on macOS, `Ctrl+Shift+P` on Windows/Linux).
2. Run **`clangd: Restart language server`**.
