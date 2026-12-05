# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

EMU65 is a Rockwell AIM-65 (6502) emulator with a Qt Quick front end. The `qt6` branch exists to port it from Qt5 to Qt6. The full list of issues found and the proposed porting plan are in `doc/qt6-porting-analysis.md`. Read it before changing anything, and update it when an item is resolved.

`doc/hardware/` holds transcriptions of the manufacturer's documentation (AIM 65 User's Guide, schematics), one file per interface. `doc/monitor/` holds the AIM-65 monitor firmware as ca65 source, assembler listing and link map; its listing matches `res/rom/AIMMON11.BIN` byte for byte, and `doc/monitor/README.md` indexes the entry points. Treat both as the authority on how the hardware behaves, above any comment in `src/`: several of those comments have been shown to be wrong. Neither is part of the build.

## Sessions

This project is worked on from several computers. Sessions do not share anything except the repository: conversation history, memory and `.claude/settings.local.json` stay where they were created. Treat the repository as the only way to tell the next session anything.

**Starting.** Run `git fetch` and read the log before touching anything — another computer may have moved the work on. Read `doc/STATUS.md`, which holds the current state, the next step and the traps. Run `hostname` and read that machine's block in `doc/dev-environments.md`; if it has none, write one. Do not assume a tool is missing until that block says so.

**Finishing.** Update `doc/STATUS.md` so it describes where the work actually stands, not where it stood when you started, then commit and push. Work left uncommitted is invisible to every other computer and is effectively lost. Re-read `doc/STATUS.md` before rewriting it: it may have been updated elsewhere since you last read it.

## Git workflow

Model: GitHub Flow. `main` is always deployable. All work happens on short-lived
branches and reaches `main` only through a Pull Request.

### Hard rules
- NEVER commit or push directly to `main`.
- NEVER use `git push --force`. On your own branch, after a rebase, use
  `git push --force-with-lease`, and only after asking.
- NEVER rewrite history on a branch someone else is using.
- NEVER merge a PR, delete a remote branch, or create a tag unless explicitly asked.
- NEVER commit secrets, `.env` files, connection strings, database dumps or
  personal data.

### Branch naming
Format: `<type>/<ticket>-<area>-<short-description>`

| type       | use for                                         |
|------------|-------------------------------------------------|
| `feature`  | new functionality                               |
| `fix`      | non-urgent bug fix                              |
| `hotfix`   | urgent fix to production                        |
| `refactor` | restructuring with no behavior change           |
| `docs`     | documentation only                              |
| `chore`    | tooling, config, dependencies, maintenance      |
| `spike`    | throwaway experiment, never merged as is        |

| area    | content                                |
|---------|----------------------------------------|
| `resys` | ReSys views and reports                |
| `arx`   | ARXivar workflows                      |
| `hql`   | HQL queries not tied to a ReSys view   |
| `db`    | PostgreSQL schema, views, functions    |
| `repo`  | cross-cutting or repository-level work |

- `<ticket>`: ticket or issue number. If there is none, omit it. Never invent one.
- `<short-description>`: English, lowercase, kebab-case, 2-5 words, ASCII only.
- Keep the whole name under 60 characters.
- One branch = one topic.

Good:
- `feature/142-resys-tenant-balance-view`
- `fix/157-arx-approval-step-timeout`
- `hotfix/163-db-invoice-view-duplicates`
- `chore/repo-update-gitignore`

Bad: `test`, `roberto-branch`, `feature/new`, `fix/Bug_Query`

### Starting work
1. Run `git status`. If there are uncommitted changes, stop and ask.
2. `git switch main && git pull --ff-only`
3. Propose the branch name, then `git switch -c <branch>`.

If the current branch does not match the requested task, say so before editing.

### Commits
Use Conventional Commits: `<type>(<area>): <summary>`

- Types: `feat`, `fix`, `refactor`, `docs`, `chore`, `test`, `perf`.
- Summary: imperative mood, lowercase, no trailing period, max 72 characters.
- Small, atomic commits. Stage files explicitly; avoid `git add -A`.
- Add a body when the reason for the change is not obvious.
- Example: `fix(db): remove duplicate rows from invoice view`

### Keeping a branch up to date
- Before opening a PR: `git fetch origin && git rebase origin/main`.
- If the branch is shared, merge `origin/main` instead of rebasing.
- On conflicts you cannot resolve with certainty, stop and ask.

### Pull Requests
- Review `git diff origin/main...HEAD` before opening the PR.
- Title follows the Conventional Commits format.
- Description must include: what changed, why, how it was tested, how to roll back.
- Link the ticket. Open as draft if the work is incomplete.
- Merge strategy: squash and merge. Delete the branch after merge.
- Do not reuse a merged branch; start a new one from `main`.

### Database, ReSys and ARXivar changes
- Every PostgreSQL change is a versioned script with its rollback script.
- NEVER run DDL or DML against a production database.
- State in the PR which environment the change was tested on.
- For exported ReSys or ARXivar definitions, do not hand-edit generated files
  unless asked. Commit the export together with a short description of the change.
- List any manual deployment steps in the PR description.

### Releases and hotfixes
- Production releases are tagged on `main` as `vYYYY.MM.DD` (add `.N` if needed).
- A hotfix branches from `main` and follows the normal PR process.

## Working rules

- All produced material (code, comments, docs, commit messages) is in English. Chat with the user in Italian.
- Do not modify code during analysis phases unless the user explicitly asks for changes.
- `src/M6502/M6502.cpp`, `include/M6502/{M6502.h,Codes.h,Tables.h}` and `src/M6502/{Debug.c,ConDebug.c}` derive from Marat Fayzullin's M6502 core (non-commercial licence, "notify me if you make any changes"). Keep changes there minimal and mark them, as the existing `LM --` / `DJS -` comments do. `Debug.c` and `ConDebug.c` are not part of the build.
- Many build artifacts and logs are tracked in git (`EMU65.exe`, `debug/`, `build/`, `Makefile*`, `vc110.pdb`, `*.pro.user*`, `leddbglog.txt`, `dbgoutput.txt`, `somefile.BIN`). Never add new ones, and ask before untracking existing ones.
- Running the app from the repo root appends to the tracked `leddbglog.txt`. Run it from a scratch directory instead (see below).

### Credentials

Git and GitHub operations run with a scoped personal access token, never with the user's own credentials. The token lives in `GH_TOKEN`, set by `.claude/settings.local.json`, which is gitignored and must stay that way.

The same file sets `GIT_CONFIG_*` so that git inside this session rewrites the `git@github.com:` remote to HTTPS and authenticates with that token, and sets `GIT_SSH_COMMAND=/bin/false` so that anything still reaching for SSH fails loudly instead of silently using the user's key. The repository's own `.git/config` is untouched: outside this session git keeps using SSH as before.

Two things follow:

- Never run git in a way that escapes this session's environment. On some machines the editor is sandboxed and commands can be sent to the host, which does not inherit these variables and would fall back to the user's SSH key. See `doc/dev-environments.md`.
- `gh` authenticates from the user's own keyring by default, which is a different and much broader credential. Either pass `GH_TOKEN` to it explicitly or do not use it.

## Build and run

Toolchain locations, build directories and how to reach them differ per machine and are recorded in `doc/dev-environments.md`. What follows holds everywhere.

There are two build systems, `EMU65.pro` for qmake and `CMakeLists.txt`; both are kept working, so a change to the source list belongs in both.

`EMU65.pro` sets `DESTDIR = $$PWD`, which overrides a plain command-line `DESTDIR` and drops the binary into the repository. Always build out of tree, passing the destination with `-after`:

```sh
qmake6 <repo>/EMU65.pro -after "DESTDIR=$B" && make -j8
```

The executable opens `qml/EMU65/main.qml` and `res/rom/AIMMON11.BIN` **relative to the current directory**, so run it from a directory holding symlinks to the repository's `qml/` and `res/`. Never run it from the repository root: besides the paths, it appends to the tracked `leddbglog.txt`.

```sh
QT_FORCE_STDERR_LOGGING=1 QT_QPA_PLATFORM=offscreen timeout 5 "$B/EMU65"
```

`QT_FORCE_STDERR_LOGGING=1` is not optional. Without it Qt sends QML errors to journald, the console stays silent, and an application that is loading nothing looks healthy.

QML lint: `qmllint qml/EMU65/main.qml qml/EMU65/aiminspector.qml`.

Headers are included by relative path, and the right one depends on depth: files directly under `src/` use `../include/...`, anything under `src/<subdir>/` needs `../../include/...`. The wrong form can still compile from some build directories, so it survives until someone builds elsewhere.

There are no tests. Optional debug tracing is enabled with `EMU65_DEBUG` in either build file; it gates `Cpu::UpdateDbgStatus`, `GetCpuDebugData` and `IOComponent::UpdateDebugStatus`.

## Architecture

**Bootstrap.** `main.cpp` creates `Aim65Proxy(Aim65::GetInstance())`. Its constructor calls `Aim65::Initialise()` → `InitialiseIOComponents()` + `InitialiseCpu()`. Each `Initialise*()` method in `src/aim65.cpp` creates a component for a fixed address range and binds it to a new `IOChannel`. The `IOChannel` constructor attaches itself to the `IOBus` singleton. `aim65.cpp` holds the authoritative AIM-65 memory map comment.

**Memory bus.** The CPU never sees memory directly:
`M6502 core → Rd6502/Wr6502 (C callbacks at the bottom of M6502.cpp) → static Cpu* → CpuChannel → IOBus::GetIOChannel(addr) → IOChannel → IOComponent::GetRegisterValue/SetRegister`.
- `IOComponent` stores registers in a `std::map<word, byte>` plus a `std::vector<word>` address list. `IOComponentIRQ` adds a back-pointer to its channel so it can raise `IOBus::SetIRQLine()`. Subclasses: `Keyboard` (R6532 RIOT, 0xA480), `Printer` (0xA800), `AudioTape` (R6522 VIA, 0xA000, stub), `LedDisplay` (0xAC00–0xAC43, not IRQ-capable). Plain `IOComponent`s back the RAM (0x0000–0x03FF), the monitor RIOT RAM (0xA400) and the monitor ROM (0xE000, loaded by `ImageLoader`).
- `IOBus` has one special case: address `0xF08C` (monitor `PRDOT0`) is routed to the printer channel, so printing is trapped instead of executing the ROM routine. `IOComponent::GetRegisterValue` also hard-codes values at `0xA800` (KB mode) and `0xA411` (printer off).
- An unmapped address throws `UnmappedMemoryException`, and nothing catches it on the CPU thread.

**CPU.** `Cpu` (singleton, `src/M6502/cpu.cpp`) wraps one `M6502` struct. `Run()` calls `Run6502()`, which loops forever and calls `Loop6502()` → `Cpu::CheckInterrupts()` every `IPeriod` cycles. It returns `INT_QUIT` when `m_halt` is set, and `INT_IRQ` when the bus IRQ line is high. `Codes.h` is the opcode `switch` body, `#include`d inside `Run6502`/`Exec6502`.

**UI layer.** `src/ui/*` holds QObject proxies (`Aim65Proxy`, `KeyboardProxy`, `LedDisplayProxy`). Each proxy registers itself in the `UiProxyCollection` singleton in its constructor. `main.cpp` exposes them to QML as context properties `aim65`, `keyboard`, `ledDisplay` (main window) and `aimInspector` (debug window, `AimInspector` singleton). The data flows like this:
- LED: `LedDisplay::SetRegister` → `LedDisplayProxy::triggerDisplayDigitChanged` → `displayDigitChanged` signal → QML calls `GetLedDisplay()`.
- Keys: QML `keyboard.pressedKey = …` → `Keyboard::onKeyPressed` → register write + IRQ.
- Debug: every `IOComponent::SetRegister` pushes a text dump into `AimInspector`.

**Threading (current, known broken).** `Aim65Proxy` is moved to a stack-allocated `QThread` in `main()`, and its `Start()` slot runs `Run6502()` forever, so that thread's event loop never runs again. Nothing else runs on that thread; the proxies, `AimInspector` and the `Keyboard` registers are touched from both threads with no synchronisation. Objects are also owned twice: proxies and channels are wrapped in independent `shared_ptr`s built from the same raw pointer. Treat lifetime and threading as unsafe until the ownership and threading sections of the analysis document are addressed. `Aim65Controller` is an unused, alternative attempt at the same thread setup.

`qtquick2applicationviewer/` is a Qt Creator wizard leftover. Its class is never used; only its `.pri` matters, because it adds `QT += qml quick` and the deployment rules.
