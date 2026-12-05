# EMU65 — current state

Hand-off between sessions, which run on more than one computer. **Read this before anything else, and update it before you stop.**

The repository is the only thing that travels. Conversation history, Claude Code memory and `.claude/settings.local.json` stay on the machine where they were made, so anything a future session needs has to be written down here.

Last updated: 2026-12-04 · the Qt5→Qt6 port merged into `master` via PR #1 (squash commit `c69c04b`). `qt6` still exists as a branch but all its work is now on `master`.

## Where the work is

Porting EMU65 from Qt5 to Qt6 is **done and merged**. Both qmake and CMake build clean on Qt 6.12.0 / GCC 16 with zero warnings (`-Wall -Wextra`). qmllint 6.12 reports zero warnings. A 5-second offscreen run produces no stderr output.

The application is now fully Qt6 and C++17: Marat Fayzullin's M6502 core is clean for Clang; all C++ types are registered as QML singletons via `QML_SINGLETON`; the QML module is embedded as a resource and type-checked by qmllint.

## Next step

The porting plan (§5) is fully done and merged. New work should branch from `master`, not `qt6`. Remaining open items listed in the analysis document:

- **E11** (deferred): resource paths are still CWD-relative and `ImageContents()` is unchecked in the `IOComponent` constructor.
- **PIA direction registers** (deferred, §4.4): `CRA`/`CRB` bit 2 not modelled.

## Deferred on purpose

- **PIA direction registers.** `CRA`/`CRB` bit 2 selects data register versus data direction register, and is not modelled, so the `$FF` the monitor writes at reset is read as display data. Harmless today: under the corrected LED decode that value leaves `W/` high, so nothing latches. It touches `IOComponent`, not just `LedDisplay`, which is why it was kept out of the LED rewrite. See §4.4.
- **E11.** Resources are opened relative to the current directory, and `ImageContents()` can return `nullptr` into the `IOComponent` constructor unchecked.

## Traps that have already cost time

- **The toolchain can look missing when it is not.** Check `doc/dev-environments.md` for this machine before concluding anything is absent. A session once recorded "this computer has no Qt6" in writing; Qt6 was installed and merely outside the editor's sandbox.
- **Someone else may have moved first.** Other computers push to the same branch. Run `git fetch` and read the log before editing, and re-read this file before rewriting it: a session nearly committed statements that contradicted work done elsewhere.
- **`EMU65.pro` sets `DESTDIR = $$PWD`**, which beats a plain command-line `DESTDIR` and drops the binary into the repository. Pass it with `-after`.
- **The executable resolves `qml/` and `res/` against the current directory**, so run it from a directory holding symlinks to both, never from the repository root, which also appends to the tracked `leddbglog.txt`.
- **Qt sends QML errors to journald.** Without `QT_FORCE_STDERR_LOGGING=1` the console stays silent and the application looks fine while loading nothing.
- **Include paths differ by depth.** Files directly under `src/` use `../include/...`; anything under `src/<subdir>/` needs `../../include/...`. A wrong one can still compile from some build directories, which is how one survived for years.
