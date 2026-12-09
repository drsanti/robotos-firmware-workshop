# Acceptance and release readiness

All checks pending until actual evidence is recorded. Source existence and compilation do not establish physical acceptance.

| Gate | Required evidence |
|---|---|
| A01 | Exact versioned SDK/preview/models approved, complete artifacts and hashes, license/privacy scan including archives |
| A02 | All 20 projects build from clean public checkout/package, no private source or credentials, each applicable board; exact commands and logs |
| A03 | Open each project independently in VS Code; supported ESP-IDF extension board configuration, build/flash/monitor without manual edits or file creation |
| A04 | Both preview images flash and boot on matched hardware, supported peripheral checks, safe recovery preserving settings |
| A05 | Each project observed on applicable real hardware, no silent synthetic fallback; expected results documented |
| A06 | Real trained IMU/KWS models on MCU without host inference; class diversity, background/idle semantics, score vectors, callbacks/actions, safe swap/rearm, fresh-board speech |
| A07 | Runtime lifecycle/concurrency and model failure regression evidence; representative >=60 min endurance, no unsafe stale actions or unbounded resource loss |
| A08 | Canonical typed events decoded by actual host subscriber through supported transport |
| A09 | Each project README matches actual source, board support, expected output and steps; no coding exercises or mandatory configuration edits |
| A10 | Full 180-minute instructor dry run including cold builds/flash, selected common and board-specific path, break and recovery |
| A11 | Exact final checkout verified on supported OS/toolchain matrix; no CI changes or unauthorized publication |

Record PASS/FAIL/NOT RUN/BLOCKED, commit/artifact hash, board/OS/toolchain, test command, logs, measured metrics and limitations. Do not claim a gate passed from a mock or synthetic fixture. Release only after required acceptance and owner authorization. If physical tests cannot run, continue independent work and mark them blocked.
