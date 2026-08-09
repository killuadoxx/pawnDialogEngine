# Project context — Dialog Engine for Pawn

This file is for future reference if conversation context is lost.

## What this project is

An include-only dialog system for SA-MP and open.mp, inspired by the inline menu/conversation patterns in grammy/menu and grammy/conversations for Node.js. It is intended for sale and portfolio use.

## Architecture

- `include/dialog-engine.inc` — Core engine.
  - Dialog creation with named handlers.
  - Dynamic ID allocation inside a user-defined reserved range.
  - Compatibility with legacy dialogs via `BASIC_DIALOGS_COUNT`.
  - ALS hooks for `OnDialogResponse`, `OnGameModeInit`, `OnPlayerDisconnect`.
  - Optional per-dialog timeouts, debug logging, and integer tags.
  - Bulk helpers: `DialogShowForAll`, `DialogHideForAll`.

- `include/inline-dialogs.inc` — Extension module.
  - Declarative multi-step dialog chains using a single engine dialog slot.
  - Automatic forward/back navigation.
  - Optional per-step handlers and chain-wide tags.

- `include/paged-dialogs.inc` — Paginated list dialogs.
  - Splits long item lists into multiple `DIALOG_STYLE_LIST` pages.
  - Automatic Next/Back navigation.

- `include/dialog-sscanf.inc` — Optional sscanf2 helpers.
  - Macros `DIALOG_SSCANF_1..4` and `DialogShowSscanfError`.

- `include/dialog-persist.inc` — Optional SQLite persistence for dialog state.

- `include/dialog-macros.inc` — Declarative macros for modular single dialogs in separate files.

- `include/dialog-engine-examples.inc` — Old example file, mostly superseded by the test gamemode. Kept for reference.

- `tests/dialog-engine-test.pwn` — Playable test gamemode with `/test`, `/menu`, `/register`, `/list`, `/hide`, `/tag`, `/help` commands.

- `examples/dialogs/login.pwn` — Modular dialog example (registration/login).

- `examples/gamemode.pwn` — Minimal gamemode showing how to wire a modular dialog.

- `docs/RU.md` and `docs/EN.md` — Russian and English documentation.

## Key design decisions

1. Include-only, no plugin. Easier to sell and install.
2. Works on both SA-MP and open.mp via `a_samp` wrapper.
3. Classic Pawn callback style, not async/await, to keep old-school scripters happy.
4. Core + extensions: `dialog-engine.inc` is required; `inline-dialogs.inc`, `paged-dialogs.inc`, `dialog-sscanf.inc`, `dialog-persist.inc` are optional.
5. `#define BASIC_DIALOGS_COUNT` controls the boundary between legacy IDs and engine IDs.
6. `dialog-macros.inc` lets each dialog live in its own file via `DIALOG(Name)` / `DIALOG_RESPONSE(Name)` / `SHOW_DLG(playerid,Name)`.

## Files and their purpose

| File | Purpose |
|------|---------|
| `include/dialog-engine.inc` | Core engine |
| `include/inline-dialogs.inc` | Multi-step inline dialog chains |
| `include/paged-dialogs.inc` | Paginated list dialogs |
| `include/dialog-macros.inc` | Declarative macros for modular dialogs |
| `include/dialog-sscanf.inc` | Optional sscanf2 helpers |
| `include/dialog-persist.inc` | Optional SQLite persistence |
| `include/dialog-engine-examples.inc` | Legacy example snippets |
| `tests/dialog-engine-test.pwn` | Test gamemode |
| `examples/dialogs/login.pwn` | Modular dialog example |
| `examples/gamemode.pwn` | Minimal example gamemode |
| `docs/RU.md` | Russian docs |
| `docs/EN.md` | English docs |
| `README.md` | Project overview |
| `LICENSE` | MIT license |
| `.gitignore` | Git ignore rules |

## Known issues / TODO

- `BASIC_DIALOGS_COUNT` should be defined before including `dialog-engine.inc` to avoid the legacy-detection warning.
- Test gamemode and example gamemode use relative include paths (`#include "../include/dialog-engine.inc"`) which may need adjustment for other project layouts.
- `dialog-persist.inc` requires the SQLite plugin (`db_*` natives).
- `dialog-sscanf.inc` requires `sscanf2` and uses numbered macros (`DIALOG_SSCANF_1..4`) because Pawn does not support variadic macro forwarding.

## Build command

```bash
qawno/pawncc.exe tests/dialog-engine-test.pwn -otests/dialog-engine-test.amx -i"qawno/include" -i"include"
```

## Run command

```bash
./omp-server.exe
```

Default port is 7777. Connect with SA-MP/open.mp client to `127.0.0.1:7777`.

## Last status

- Core engine implemented and compiling.
- Inline dialog extension implemented and compiling.
- Paginated list dialogs implemented and compiling.
- Timeout and debug features added to core.
- Declarative modular dialog macros added.
- Test gamemode has standalone dialogs, inline chain, and paginated list.
- Documentation in Russian and English updated.
- Includes moved to root `include/` folder for easy distribution.
- Repository prepared for GitHub: `LICENSE`, `.gitignore`, `tests/`, `examples/`.
