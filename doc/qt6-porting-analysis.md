# EMU65 — Qt5 → Qt6 Porting Analysis

Date: 2026-12-01 · Branch: `qt6` (base commit `0d9540f`) · Toolchain checked: Qt 6.12.0 (`qmake6`), GCC, openSUSE.

Analysis only: no source file was changed to produce this report.

## 1. Executive summary

| Area | Status under Qt6 | Effort |
|---|---|---|
| C++ compile | **Builds and links today** with `qmake6` (warnings only) | Low |
| QML | **Both windows fail to load**: `QtQuick.Controls 1.0` no longer exists | Medium |
| Build system | Works, but is a Qt Creator 2.x wizard template (Maemo/Harmattan/BlackBerry) that writes the binary into the source tree | Medium |
| Runtime paths | Every resource is opened relative to the CWD | Low/Medium |
| Threading and ownership | Data races, double ownership, uncaught exceptions on the CPU thread. These are **not** caused by Qt6, but they are the cause of the known SIGABRT/SIGSEGV and they block a reliable port | High |

The Qt-specific C++ changes are small. Most of the work is in QML (Controls 1 → Controls 2), the build and resource system, and fixing the threading and ownership model.

## 2. Verified facts (commands actually run)

- Out-of-tree build: `qmake6 EMU65.pro -after "DESTDIR=<builddir>" && make -j8` → exit 0.
- Without `-after`, the `DESTDIR = $$PWD` line in `EMU65.pro` overrides a command-line `DESTDIR` and drops `EMU65` into the repository root.
- Running `QT_FORCE_STDERR_LOGGING=1 QT_QPA_PLATFORM=offscreen ./EMU65` (CWD with `qml/` and `res/` present):
  ```
  QQmlApplicationEngine failed to load component
  qml/EMU65/main.qml:2:1: module "QtQuick.Controls" version 1.0 is not installed
  qml/EMU65/aiminspector.qml:2:1: module "QtQuick.Controls" version 1.0 is not installed
  ```
  The process keeps running with no window. The `QThread` running the CPU stays at about 99% CPU.
- Without `QT_FORCE_STDERR_LOGGING=1`, Qt sends these messages to journald, so the console shows nothing. Keep this in mind when debugging.
- `qmllint` (Qt6) reports, besides the missing types: deprecated implicit `Connections` handlers, deprecated injected `event` parameter, unqualified access to context properties, `parent.Center` (no such member), and conflicting anchors.

## 3. Qt6-specific issues

### 3.1 QML — blocking

| # | Location | Issue | Qt6 fix |
|---|---|---|---|
| Q1 | `qml/EMU65/main.qml:2`, `aiminspector.qml:2` | `import QtQuick.Controls 1.0`: Controls 1 was removed in Qt6 | `import QtQuick.Controls` (Controls 2). `ApplicationWindow`, `menuBar: MenuBar { Menu { MenuItem/Action } }` exist with similar names, but the API is not identical (`MenuItem.onTriggered` works; use `Action` for shortcuts) |
| Q2 | `main.qml:20`, `main.qml:138` | `aim65Controller.Start()` refers to a context property that is commented out in `main.cpp:28` → `ReferenceError` | Expose a controller (or `aim65`) consistently |
| Q3 | `main.cpp:16-17` vs `:26-30` | `QQmlApplicationEngine(url)` loads QML **in the constructor**, before the context properties are set, so the initial bindings see `undefined` | Create the engine, set the context properties, then call `engine.load()`. Better: register types with `QML_ELEMENT`/`QML_SINGLETON` + `qt_add_qml_module` |
| Q4 | `main.cpp:16-17` | Two `QQmlApplicationEngine` instances (one per window) | One engine is enough; the inspector can be a second `Window` loaded by the same engine |

### 3.2 QML — deprecations and latent bugs

| # | Location | Issue |
|---|---|---|
| Q5 | `main.qml:204`, `aiminspector.qml:254,267,281,295,309` | `Connections { onFoo: ... }` is deprecated → `function onFoo() { ... }` |
| Q6 | `main.qml:225` | `Keys.onPressed: { ... event ... }`: injected parameter is deprecated → `Keys.onPressed: (event) => { ... }` |
| Q7 | `main.qml:226` | `keyboard.pressedKey = event.key`: `event.key` is a `Qt::Key` (e.g. `0x01000004` for Return, same code for `a` and `A`) assigned to a `char` property, so it is truncated. Use `event.text`, with an explicit mapping for special keys |
| Q8 | `main.qml:184` | `anchors.horizontalCenter: parent.Center` (typo), and it conflicts with the `left`/`right` anchors |
| Q9 | everywhere | `qsTr()` used on colours and on dynamic strings (`qsTr(ledDisplay.GetLedDisplay())`): harmless but wrong |
| Q10 | everywhere | Versioned imports (`QtQuick 2.0`, `QtQuick.Window 2.0`) still work; Qt6 style is versionless imports |
| Q11 | `aim65proxy.h:20`, `keyboardqtproxy.h:17` | `Q_PROPERTY` without `NOTIFY` but bound from QML → "non-NOTIFYable property" warnings; `GetResetButton()` always returns `true` |
| Q12 | `main.qml:47` etc. | Images loaded as `../../res/img/*.png`, relative to the QML file location. This breaks as soon as QML moves into a resource/module |

### 3.3 Build system

| # | Issue | Recommendation |
|---|---|---|
| B1 | `qtquick2applicationviewer/*` is a Qt Creator wizard template (`qtcAddDeployment`, Maemo5, Harmattan, BlackBerry, `Q_WS_SIMULATOR`). The `QtQuick2ApplicationViewer` class is compiled but **never used** | Remove it; move to CMake |
| B2 | Qt6's recommended build system is CMake (`qt_add_executable`, `qt_add_qml_module`, `qt_add_resources`). qmake is still supported | Write a `CMakeLists.txt`; keep `.pro` only during the transition |
| B3 | `CONFIG += c++14` has no effect: Qt6 requires and forces C++17 | Declare `CMAKE_CXX_STANDARD 17` (or 20) |
| B4 | `DESTDIR = $$PWD` writes the binary into the source tree | Remove it; build out of tree |
| B5 | Build artifacts and personal files are committed: `EMU65.exe`, `debug/*.obj`, `vc110.pdb`, `build/*.o`, `Makefile*`, `EMU65.pro.user*`, `*.txt` logs, `somefile.BIN`, `res/rom/#AIMMON11.OBJ#`, `include/iocomponents/printer.h~`. There is no `.gitignore` | Add a `.gitignore` and untrack them (needs user approval) |
| B6 | `OTHER_FILES += EMU65/qml/EMU65/main.qml`: wrong path | Becomes irrelevant with `qt_add_qml_module` |

### 3.4 C++ / Qt API (minor)

| # | Location | Issue |
|---|---|---|
| C1 | `M6502.h` (all prototypes), `M6502.cpp:297,367,372,384,396` | The `register` keyword is ill-formed in C++17. GCC only warns (`-Wregister`), **Clang treats it as an error**. Remove it, or compile `M6502.cpp` as C/C++14 |
| C2 | `main.cpp:24`, `aim65controller.cpp:8`, `qtquick2applicationviewer.cpp:50` | String-based `SIGNAL()/SLOT()` still works in Qt6; use pointer-to-member `connect` for compile-time checking |
| C3 | all `QObject *parent = 0` | → `nullptr` |
| C4 | `aiminspector.h` included by `iocomponent.h` | The emulation core depends on `QObject` (AimInspector). This breaks the stated "frontend-agnostic" layering and pulls Qt into the CPU hot path |

## 4. Runtime and architecture issues (independent of Qt version, but blocking)

These explain the "SIGABRT and/or SIGSEGV" in commit `02fa392`.

### 4.1 Threading

| # | Location | Issue |
|---|---|---|
| T1 | `main.cpp:22-25`, `aim65proxy.cpp:19-23` | `Aim65Proxy` is moved to `aimThread`, and its `Start()` slot calls `Run6502()`, an infinite loop. That thread's event loop never runs again, so no queued call can reach the proxy |
| T2 | `main.cpp:22` | `QThread aimThread` lives on the stack of `main()`. When `app.exec()` returns, the thread is destroyed while still running → `QThread: Destroyed while thread is still running` → **abort**. No stop path exists (`Cpu::Halt()` is never reachable from QML) |
| T3 | `cpu.h:117` | `m_halt` is a plain `bool` written by the GUI thread (`SetResetButton`) and read by the CPU thread (`CheckInterrupts`) → data race; must be `std::atomic<bool>` |
| T4 | `aim65proxy.cpp:25` | QML writes `aim65.resetButton` → `SetResetButton()` runs **in the GUI thread** on an object that lives in another thread, and calls `Cpu::Reset()` / `Start()` (which re-enters `Run6502` on the GUI thread, freezing the UI) |
| T5 | `leddisplayqtproxy.cpp:30-65` | `m_ledDisplays` is written by the CPU thread (`triggerDisplayDigitChanged`) and read by the GUI thread (`GetLedDisplay`) with no synchronisation. The signal is queued (the proxy lives in the GUI thread), the data is not |
| T6 | `iocomponent.cpp:93-98`, `aiminspector.cpp` | **Every** memory write calls `AimInspector::Set*Status()` from the CPU thread: it assigns a `QString` member read by the GUI thread and emits a signal. Data race on `QString` → very likely SIGSEGV source. It also builds a 33-line `sprintf` dump on every write (massive slowdown) |
| T7 | `keyboardqtproxy.cpp:23-27` | The key press is written from the GUI thread straight into `Keyboard` registers and `IOBus::m_irqLine`, both read by the CPU thread with no synchronisation |

**Suggested model:** a single `EmulatorWorker` (QObject) living in its own `QThread`. It runs the CPU in timed slices (`Exec6502` with N cycles, then returns to the event loop via a `QTimer` or `QMetaObject::invokeMethod(..., Qt::QueuedConnection)`) so it can receive queued commands (reset, key press, stop). It publishes immutable snapshots (LED string, debug text) to the GUI through queued signals that carry the data by value. On shutdown: `requestInterruption()` / `quit()` + `wait()` before `QThread` is destroyed.

### 4.2 Ownership and lifetime (double free / use-after-free)

| # | Location | Issue |
|---|---|---|
| O1 | `aim65proxy.cpp:16`, `keyboardqtproxy.cpp:15`, `leddisplayqtproxy.cpp:27` | `RegisterProxy()` wraps `this` in a new `std::shared_ptr` → the collection owns the object while it also has a QObject parent/owner |
| O2 | `leddisplay.cpp:74` | `LedDisplay` builds a **second** independent `shared_ptr` from the same `LedDisplayProxy*` → double delete |
| O3 | `aim65proxy.cpp:5`, `aim65controller.cpp:6` | `shared_ptr<Aim65>` around a singleton; `shared_ptr<Aim65Proxy>` around a pointer already owned by `UiProxyCollection` |
| O4 | `iobus.cpp:29`, `iocomponentirq.cpp:28` | `IOBus` holds `shared_ptr<IOChannel>(raw)` **and** `IOComponentIRQ::m_channel` builds another `shared_ptr` from the same raw pointer → double delete; and `IOChannel::~IOChannel` calls `IOBus::DetachIOChannel` while the bus vector is being destroyed |
| O5 | `keyboardqtproxy.h:30` | `shared_ptr<Keyboard>` while `IOChannel::m_component` is a `unique_ptr` to the same object |

Use one clear owner: `Aim65` owns the components (by value or `unique_ptr`), channels hold non-owning references, and proxies are QObjects owned by Qt (parent) or by `main()`.

### 4.3 Emulation correctness

| # | Location | Issue |
|---|---|---|
| E1 | `iobus.cpp:101-104` | Any access to an unmapped address throws `UnmappedMemoryException`. Nothing catches it on the CPU thread → `std::terminate` → **SIGABRT**. On a real AIM-65, unmapped reads return bus noise (often `0xFF`). The expansion space (0x0400–0x9FFF) and the optional ROMs (0xB000–0xDFFF) are unmapped |
| E2 | `unmappedmemoryexception.h:9` | `what()` lacks `const noexcept`, so it **does not override** `std::exception::what()`; the header guard is misspelled (`UNMAPPEDMEMORYEXCEPION_H`) |
| E3 | `iobus.cpp:52-59`, `printer.cpp:31-43` | Non-void functions with paths that return nothing → UB (`-Wreturn-type`) |
| E4 | `printer.cpp:54-62` | `bufferContents` is read uninitialised, and the condition is inverted (reads only when garbage > 0) |
| E5 | `cpu.h:102`, `aim65proxy.cpp:21` | `M6502 m_cpu` is never zero-initialised and `Reset6502()` is not called before `Run6502()` (commented out). `PC`, `IPeriod`, `ICount` and `Trap` start as garbage. `IPeriod` is never set |
| E6 | `leddisplay.cpp` (whole decode path) | Every stage of the LED write path is wrong: digit address, chip-select polarity, write-strobe polarity and timing, character data, cursor. Verified against the hardware documentation and written up separately in **§4.4** |
| E7 | `aiminspector.cpp:87` | `SetPrinterStatus` writes `m_ledStatus` |
| E8 | `keyboardqtproxy.h:29` | `m_pressedKey` is uninitialised |
| E9 | `iobus.cpp:61-107`, `iochannel.cpp:38-51` | Every CPU memory access linearly scans every channel's address vector, and copies a `shared_ptr` per channel (atomic refcount). This is O(channels × range) per access: tens of thousands of comparisons per opcode. A 64 KiB lookup table of channel pointers would be O(1) |
| E10 | `leddisplay.cpp:193-198, 221-225`, `cpu.cpp:54` | Opens/appends a log file (`leddbglog.txt`, tracked in git; `var/log/dbgoutput.log`) for every displayed character, on the CPU thread |
| E11 | `aim65.cpp:32`, `fileprinter.cpp:3`, `audiotape.cpp:27`, `main.cpp:16-17` | All paths are relative to the CWD (`res/rom/AIMMON11.BIN`, `qml/EMU65/main.qml`) or to an assumed build directory (`../../res/printer.txt`). If the ROM is missing, `ImageContents()` returns `nullptr` and the `IOComponent` constructor dereferences it |

### 4.4 LED display (E6 in detail)

Three independent sources agree on the protocol, and all three contradict `src/iocomponents/leddisplay.cpp`:

1. *AIM 65 User's Guide* §7.2.7, Figure 7-9 (schematic) and Tables 7-5 to 7-7, transcribed in `doc/hardware/led-display.md`.
2. The official AIM-65 monitor listing, routine `OUTDD1` at `$EF7B`, whose own comments state the protocol (`PA=W,CE ,A0 A1 (6520)`, `AND #03 ;IN THAT CHIP`, `EOR #$FF ;W=1 , CE=0 & A1,A0`, `EOR #$80 ;SET W=0`, `ORA #$7C ;SET CE=1`, `ORA #$80 ;NO CURSOR`).
3. The capture in `LED Tracing.txt`, whose `BC → 3C → 7C → FF` sequence matches `OUTDD1` instruction by instruction.

#### The hardware protocol

Port A (`RA`, `$AC00`) carries, **all complemented** because `OUTDD1` ends with `EOR #$FF`: `A0` = bit 0, `A1` = bit 1, `CE1/`–`CE5/` (DS1–DS5) = bits 2–6, `W/` = bit 7. Port B (`RB`, `$AC02`) carries `D0`–`D6` = bits 0–6 and `CU/` = bit 7. `CE/`, `W/` and `CU/` are all active low.

A character write is a four-step sequence on `RA` with the data byte written to `RB` in the middle. For character position 19 it is exactly: `BC` (address + chip selected, `W/` still high), `RB` ← character, `3C` (`W/` low → **this is the latch**), `7C` (`CE/` released), `FF` (idle).

Because of the complement, decoding is clearest on `inv = (byte)~RA`: digit = `inv & 0x03`, selected chip = the single set bit in `inv & 0x7C`, latch = `inv & 0x80`.

Digit numbering: `A1A0 = 00` is the **rightmost** digit of a device, `11` the leftmost (Table 7-7). The monitor's pre-complement index `k = position & 3` therefore runs left to right, which is what the listing's `;CHR 00-03 ENA BY $AC04-AC07` means. Position 0 of the 20-character line is the leftmost, on DS1.

#### What the code gets wrong

| Stage | Current code | Correct |
|---|---|---|
| Digit address | `RA << 6` (`GetTargetDisplayFromAddrRegister`), `RA >> 6` (`GetCursorTargetDisplaysFromAddrRegister`) | `(~RA) & 0x03` |
| Chip select | `switch (RA & DISPLAY_MASK)` expects exactly one bit **set** | The selected chip's bit is **clear**: decode `(~RA) & 0x7C`. As written, a real write (`RA = 0x3C`) matches no `case`, falls to `default` and returns the sentinel `5`, so the character branch never runs |
| Write strobe | `if ((value & RA_W) > 0)` latches when bit 7 is **high** | Latch when bit 7 is **low**, and only then. Triggering on bit 7 high fires on the `BC` write, which precedes the `RB` write, so it would capture the *previous* character |
| Character data | `cleanChar = reg >> 1` | `reg & 0x7F`. The device shows `$20`–`$5F` only (Table 7-6) |
| Cursor detect | `CursorEnabled()` requires `RB & 0x80` set | Inverted: `CU/` set means **no cursor** (`ORA #$80 ;NO CURSOR` before every character). This is why `CursorEnabled()` is true on every character write and `OutputCursor()` always wins |
| Cursor semantics | `OutputCursor()` uses the address lines and writes `'*'` into the character buffer | With `CU/` low the address lines are **DON'T CARE**; `D3`–`D0` enable the cursor in digits 3–0 respectively. The cursor is a non-destructive overlay of all 16 segments: "upon removal the last stored displayed character is restored" |
| PIA registers | `$AC00`/`$AC02` always treated as data registers | `CRA`/`CRB` bit 2 selects data register vs. data direction register. At reset (`$E0FE`) the monitor writes `CRA=CRB=0`, then `$FF` to `$AC00`/`$AC02` as **DDRA/DDRB**, then `CRA=CRB=$04`. That `$FF` is currently misread as display data |
| Comment block | `0xAC04 - DISP 1 DIG 0 CH 4` … `0xAC07 - DISP 1 DIG 3 CH 1` | Mirrored. The listing maps `$AC04+k` to `CHR k` left to right. `DISPLAY_MASK`'s `// 0x3E` is also wrong: it is `0x7C` |

#### Evidence that the character path is dead

`leddbglog.txt` (tracked, 196477 lines) contains **196477 blank lines and zero `EFF ADDRESS` lines**. `EFF ADDRESS` is logged only inside the character branch of `SetRegister`; the blank lines come from `OutputCursor()`, which builds a string with `sprintf` and then writes only `std::endl` (see §6). So at runtime the cursor branch ran every single time and the character branch never ran once — exactly what the inverted `CU/` and `CE/` polarities predict.

#### Consequence for the fix

Correcting the digit mask alone changes nothing visible. The whole decode path has to be rewritten together, and the cursor has to become a per-digit overlay flag rather than a character.

## 5. Suggested porting plan (for approval)

1. **Hygiene**: `.gitignore`, untrack artifacts, drop `qtquick2applicationviewer`, add `CMakeLists.txt` (C++17, `qt_add_qml_module` with QML + images, `qt_add_resources` for the ROM). Keep `.pro` until CMake is verified.
2. **QML to Controls 2**: imports, `ApplicationWindow`/`MenuBar`, `Connections` functions, `Keys.onPressed` arrow function, `event.text` for keys, fix anchors. Single engine, context objects set before `load()`, or `QML_ELEMENT`/`QML_SINGLETON`.
3. **Ownership**: remove every `shared_ptr(this)` / `shared_ptr(raw)` double ownership; one owner per object.
4. **Threading**: worker + sliced execution, atomic halt flag, queued commands in, data snapshots out, clean shutdown.
5. **Emulation fixes**: unmapped reads → `0xFF` (no throw), Reset before Run, `IPeriod`, the whole LED decode path (§4.4), printer buffer, O(1) address decode, remove hot-path file logging (or gate it on `EMU65_DEBUG`).
6. **C++17 cleanup**: `register`, `nullptr`, PMF `connect`, warning-free build with `-Wall -Wextra`.

Steps 1–2 make the app run on Qt6. Steps 3–4 make it stable. Step 5 makes it emulate correctly.

## 6. Static analysis triage (CodeCek scan)

Scan: commit `0d9540f` (`master`), 2026-12-01 20:53 UTC, tools `semgrep:cpp`, `semgrep:secrets`, `gitleaks:secrets`, `cppcheck:c-cpp`. 56 findings (3 high, 33 medium, 20 low). Secret scanners: no findings. The `qt6` branch only adds documentation on top of `0d9540f`, so line numbers match the current code. Every finding was checked by hand against the source (cppcheck is not installed locally, so the scan was not re-run).

| Group | Count | Findings | Verdict | Action |
|---|---|---|---|---|
| A. Dead code | 29 | All findings in `src/M6502/Debug.c` (20) and `src/M6502/ConDebug.c` (9), including 2 of the 3 "high" (`uninitvar J/F`, Debug.c:155) | Neither file is in `EMU65.pro`. Neither can compile: they include `NES.h` / `Console.h`, which do not exist, and reference `SRAM`, `VPage`, `SPRITES16` from another Fayzullin emulator. `J`/`F` are passed by value and overwritten immediately in `ShowCpuStatus`, so they are harmless | Delete both files (do not fix) |
| B. Scanner configuration | 1 | `cppcheck.unknownMacro`, `include/debug/aiminspector.h:20` (third "high") | cppcheck does not know `Q_PROPERTY` | Run cppcheck with `--library=qt`; not a bug |
| C. Real bugs | 6 | `uninitMemberVarPrivate Cpu::m_cpu` (cpu.cpp:6); `unreadVariable displayPosition` (leddisplay.cpp:277–293, ×5) | `m_cpu` uninitialised = §4.3 E5 (**high priority** in practice). `displayPosition` is a symptom of the LED decode bug §4.3 E6, detailed in §4.4 | Fix: zero-initialise `M6502`, set `IPeriod`, `Reset6502()` before `Run6502()`; rewrite the LED decode path per §4.4 |
| D. `sprintf` in compiled code | 10 | cpu.cpp:82, 89, 94, 97; iocomponent.cpp:106, 110, 123, 129; leddisplay.cpp:195, 223 | No overflow is possible with the current formats: maximum output is about 55/128, 14/128 and 50/64 bytes | Hardening: `snprintf` or `std::string`/`QString::asprintf` |
| E. Style | 8 | `noExplicitConstructor` (cpuchannel.h:17, imageloader.h:18, aim65controller.h:13); `missingOverride` (cpuchannel.h:31, 35; leddisplayqtproxy.h:28); `passedByValue` (fileprinter.cpp:13); `useInitializationList` (aim65controller.cpp:6) | Valid. `override` is also missing in many classes the scanner did not list (IOChannel, KeyboardProxy, Aim65Proxy, LedDisplay, Printer, Keyboard...). `Aim65Controller` is slated for removal | C++17 cleanup phase |
| F. Third-party core style | 2 | `clarifyCalculation`, `include/M6502/Codes.h:106–107` | `Rg&R->A? 0:Z_FLAG` parses as `(Rg&R->A)?0:Z_FLAG`, which is correct BIT semantics | Leave as is, or add parentheses (Fayzullin core: minimal changes) |

Additional issues found during the verification and not reported by the scanner:

- `src/M6502/cpu.cpp:88, 93, 107`: the statement `S[stringBufferSize];` reads `S[128]`, out of bounds. It has no effect, but it is undefined behaviour (only under `EMU65_DEBUG`). Remove it.
- `src/iocomponents/leddisplay.cpp:223`: a `sprintf` fills `S`, which is never used. The surrounding code opens and closes `leddbglog.txt` for every cursor digit (see §4.3 E10).

Conclusion: none of the 3 "high" findings is a real defect. The most significant real issue is the "medium" `Cpu::m_cpu` uninitialised.

## 7. Work log

The current state, the next step and the open deferrals live in `doc/STATUS.md`, which is the hand-off between sessions. This section is the record of what was done and why, kept because the reasoning is often more useful than the diff.

- [x] Full code analysis and Qt6 test build (§1–§5)
- [x] Static analysis triage (§6)
- [x] Group A: `Debug.c` — removed all three `#ifdef INES` blocks (NES include, help entries, P/R/S cases). Files kept for future AIM-65 debugger work; `ConDebug.c` unchanged (no NES code).
- [x] Group C (partial): `cpu.cpp` — zero-initialised `m_cpu`, set `IPeriod = 1000`, added `Reset6502()` call in `Run()` before `Run6502()`.
- [x] LED protocol verified against the AIM 65 User's Guide §7.2.7 (schematic + tables, transcribed in `doc/hardware/led-display.md`), the official monitor listing (`OUTDD1` at `$EF7B`) and `LED Tracing.txt`. Verdict and full specification in §4.4.
- [x] Group C: `leddisplay.cpp` / `leddisplayqtproxy.*` decode path rewritten per §4.4 — digit `(~RA) & 0x03`, device from the cleared bit of `(~RA) & 0x7C`, latch on `W/` low, character `RB & 0x7F`, cursor as a non-destructive per-digit overlay, dead debug file I/O and the superseded commented-out `SetRegister` removed. **Builds clean** with Qt 6.12 (the only warning in those files is the pre-existing unused `address` parameter), and the binary runs for seconds without crashing. The decode arithmetic was also checked with a standalone program driven by the exact `OUTDD1` byte sequence: one latch per character, correct device and column for all 20 positions, cursor non-destructive, and `  ROCKWELL AIM 65   ` rendering back identical.
- [x] Fixed `src/iocomponents/leddisplay.cpp:1`, which included its header as `../include/...` while its nine sibling files use `../../include/...`. It resolved only by accident of the include paths of one particular build directory, and broke the build from another.
- [ ] PIA direction registers: model `CRA`/`CRB` bit 2 so `$AC00`/`$AC02` writes reach DDRA/DDRB at reset instead of the data registers (§4.4, last rows). Kept separate on purpose: it touches `IOComponent`, not just `LedDisplay`. Harmless to defer — under the corrected decode the reset-time `$FF` leaves `W/` high, so it no longer latches anything.
- [x] Group D: `snprintf` hardening in `cpu.cpp` (4 calls, 3 dead `S[stringBufferSize];` statements removed) and `iocomponent.cpp` (4 calls). `leddisplay.cpp` and `OutputCursor()` already clean from Group C.
- [x] Group E: `explicit`/`override`/`nullptr`/const-ref/init-list — `cpuchannel.h` (`explicit`, `override` on destructor/Read/Write); `imageloader.h` (`explicit`); `aim65controller.h` (`explicit`, `nullptr`); `aim65controller.cpp` (initializer list, SIGNAL/SLOT → PMF connect); `leddisplayqtproxy.h` (`nullptr`, `override` on destructor/RegisterProxy); `fileprinter.h/cpp` (`const std::string &`). Builds clean.
- [x] §5 step 1 (repository hygiene + CMake):
  - `.gitignore` expanded; 393 tracked artifacts (build/, debug/, doc/html/, Makefile*, binaries, logs) removed from index.
  - `qtquick2applicationviewer/` deleted; `EMU65.pro` updated (`QT += qml quick` explicit, c++14→c++17, no more `qtcAddDeployment`); broken include path in `aim65controller.h` fixed.
  - `CMakeLists.txt` added (Qt6, C++17, AUTOMOC, `-Wall -Wextra`). Both qmake and CMake builds verified on Qt 6.12.0 — zero errors, same runtime output (Q1 QML blocker as expected). QML files still loaded from filesystem; `qt_add_qml_module` deferred to step 2.
- [x] §5 step 2: QML migration to Controls 2.
  - Q1: imports updated to unversioned QtQuick/QtQuick.Controls/QtQuick.Window.
  - Q2: `aim65Controller.Start()` → `aim65.resetButton = true` (uses existing Q_PROPERTY; controller was never exposed as context property).
  - Q3+Q4: `main.cpp` rewritten — single `QQmlApplicationEngine`, context properties set before `engine.load()`, both windows loaded by the same engine.
  - Q5: all `Connections { onFoo: {...} }` → `function onFoo() {...}` form (main.qml + aiminspector.qml).
  - Q6+Q7: `Keys.onPressed: (event) => { if (event.text.length > 0) keyboard.pressedKey = event.text; event.accepted = true }`.
  - Additional: removed `qsTr()` from all color/border.color properties (Qt6 type checker rejects string-returning function calls for `color` properties); removed invalid `parent.Center` anchor and conflicting `anchors.horizontalCenter`+`anchors.left` on STEP Text; PMF connect for aimThread.
  - `[unqualified]` warnings for context properties remain (expected with `setContextProperty`; fix deferred to step 6 / `QML_ELEMENT` registration).
  - Runtime: QML loads cleanly. Crash on startup from pre-existing cross-thread `AimInspector` signal (§T findings); this is §5 step 3.
- [x] §5 step 3: Ownership fixes.
  - `UiProxyCollection` changed from `shared_ptr` members to raw non-owning pointers; `InsertXProxy` signatures updated accordingly.
  - All three `RegisterProxy()` implementations now pass `this` directly instead of constructing a `shared_ptr` from it.
  - `Aim65Proxy::m_aim65` and `KeyboardProxy::m_keyboard` changed from `shared_ptr` (wrapping objects they did not own) to raw non-owning pointers.
  - `KeyboardProxy` and `LedDisplayProxy` were leaked local `new` expressions in `aim65.cpp`; now stored as `m_keyboardProxy`/`m_ledProxy` members of `Aim65`, deleted in `~Aim65`.
  - `nullptr` and `override` applied to `Aim65Proxy` and `KeyboardProxy` headers.
  - Builds clean; runtime behaviour unchanged (cross-thread `AimInspector` crash is §5 step 4).
- [x] §5 step 4: Threading rewrite.
  - T1/T2: `Run6502()` (infinite loop) replaced by `QTimer`-driven timed slices via `Exec6502(50000)`. `EXEC6502` defined in both build files. `Aim65Proxy::Start()` starts a zero-interval QTimer; each tick calls `Cpu::ExecuteOpcode(SLICE_CYCLES)`. Worker event loop runs between ticks, enabling queued delivery of commands. `Stop()` calls `thread()->quit()`; `main()` calls `aimThread.wait()` for clean shutdown.
  - T3: `Cpu::m_halt` → `std::atomic<bool>`.
  - T4: `Aim65Proxy::SetResetButton()` (GUI thread) dispatches `Reset()`/`Stop()` to worker via `QMetaObject::invokeMethod(..., Qt::QueuedConnection)`.
  - T5: `displayDigitChanged` signal carries a `QString` snapshot; QML uses the parameter directly, removing the cross-thread read of `m_ledDisplays`.
  - T6: `IOComponent::UpdateDebugStatus` and its call in `SetRegister` gated behind `EMU65_DEBUG`. `AimInspector::GetInstance()` called from `main()` before the worker thread starts (GUI-thread affinity).
  - T7: `KeyboardProxy::SetPressedKey()` emits `keyPressed(char)` signal; `Aim65Proxy::deliverKey()` (worker thread) calls `Keyboard::onKeyPressed()`. `KeyboardProxy::GetKeyboard()` accessor added. `m_pressedKey` initialised to `'\0'`.
  - Runtime: app runs the full 5-second test window with zero error output (previous crash from AimInspector cross-thread signal is gone).
- [x] §5 step 5: Emulation fixes.
  - E1/E2/E3: `IOBus::Read` returns `0xFF` for unmapped addresses and `GetIOChannel` returns `nullptr` instead of throwing. `UnmappedMemoryException` (header, source, build-file entries, the throw site and the defensive `catch` in `Aim65Proxy::runSlice`) removed. The dead `0xFF74` debug block in `GetIOChannel` dropped.
  - E9: O(1) address decode. Added a mutable 64 KiB `std::array<IOChannel*, 0x10000>` lookup table on `IOBus`, rebuilt lazily (dirty flag set on attach/detach) off the hot path. The former linear scan with a per-channel `shared_ptr` copy is gone. PRDOT0 printer trap and first-attached-wins semantics preserved in `RebuildLut`.
  - E4: `Printer::PrintBuffer` read `bufferContents` uninitialised and only fetched a byte when that garbage was non-zero, so the buffer was never read. Now reads all 20 IBUFM bytes unconditionally and passes the full length to `FilePrinter` (which already skips NUL slots). E3: the PRDOT0 branch of `Printer::GetRegisterValue` now returns RTS (`0x60`) instead of falling off the end.
  - E7: `AimInspector::SetPrinterStatus` wrote `m_ledStatus`; now writes `m_printerStatus`.
  - Already done in earlier work and re-confirmed: E5 (Reset/IPeriod, Group C), E6 (full LED decode, Group C), E8 (`m_pressedKey` init, step 4), E10 (hot-path file logging — `leddisplay.cpp` cleaned in Group C; `cpu.cpp` logging gated under `EMU65_DEBUG`; `fileprinter.cpp` runs only on a buffer flush, not per character).
  - Both qmake and CMake builds clean on Qt 6.12.0 / GCC (only the pre-existing sign-compare in `DetachIOChannel` and unused-parameter in `Printer::UpdateDebugStatus` warnings). Runtime: full 5 s offscreen window, exit 124, zero output — no more SIGABRT from an unmapped boot-time access.
- [ ] E11 (not in step 5 scope): CWD-relative resource paths and the unchecked `ImageContents()` nullptr in the `IOComponent` constructor. Deferred.
- [x] §5 step 6: Final C++17 cleanup — complete.
  - `register` keyword removed from Marat Fayzullin's M6502 core (`M6502.h`, `M6502.cpp`); marked `LM --`.
  - Missing `override` specifiers added to `IOChannel::Write/Read`, `Keyboard::UpdateDebugStatus`, `Printer::GetRegisterValue/UpdateDebugStatus`, `LedDisplay::SetRegister/UpdateDebugStatus`.
  - All `-Wall -Wextra` warnings eliminated: unused parameters (`[[maybe_unused]]`), sign-compare in `IOBus`/`ImageLoader`, member init order in `KeyboardProxy`.
  - `QML_SINGLETON`/`QML_NAMED_ELEMENT`/`QML_UNCREATABLE` added to `Aim65Proxy`, `KeyboardProxy`, `LedDisplayProxy`, `AimInspector`. `setContextProperty` replaced with `setExternalSingletonInstance` (Qt 6.12). `loadFromModule` replaces `load(QUrl)`. `qt_add_qml_module` added to CMake; `CONFIG += qmltypes` to qmake. QML files renamed `Main.qml`/`DebugWindow.qml`; images and QML embedded as resources. qmllint 6.12 reports zero warnings.
  - Both qmake and CMake builds clean on Qt 6.12.0 / GCC 16. Runtime: 5 s offscreen run, exit 124, zero stderr output.
