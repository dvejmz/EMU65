# Development environments

This project is worked on from more than one computer, and they do not resemble each other. Run `hostname` at the start of a session and read the matching block below. **If there is no block for this machine, write one before you need it** — the next session on it will start from whatever you leave here.

Record only what is specific to the machine. Facts that hold everywhere belong in `CLAUDE.md`.

---

## `aio`

openSUSE Tumbleweed.

**The editor is a Flatpak**, `com.vscodium.codium` on the `org.freedesktop.Sdk` 26.08 runtime, so the shell starts inside its sandbox. This matters more than anything else here: `/usr` inside the sandbox belongs to the runtime, not to the machine, so the host toolchain is invisible and `/tmp` is private. A tool that reports as absent is very probably just on the other side of the boundary.

Reach the host with `flatpak-spawn --host`:

```sh
flatpak-spawn --host sh -lc 'qmake6 --version'
```

The host environment is not inherited. Variables set for this session, including the GitHub token, do not cross, and anything launched with `flatpak-spawn` therefore runs with the user's own credentials unless they are passed explicitly.

The scoped GitHub PAT (*Contents: Read and write*, *Metadata: Read*, *Pull requests: Read and write*) is stored in the user's keyring under attributes `service=claude-code account=github`, labelled "Claude Code GitHub PAT". The `credential.helper` in `.claude/settings.local.json` looks it up with `secret-tool lookup service claude-code account github` and falls back to `$GH_TOKEN` (left empty) only if that fails, so the token is never in plaintext in that file.

| | |
|---|---|
| Qt 6 | 6.12.0, `qmake6` on the host, headers under `/usr/lib64/qt6` |
| Qt 5 | `qmake-qt5`, present |
| CMake | 4.5.1 |
| cc65 | `ca65` and `ld65` on the host, for `doc/monitor/` |
| `gh` | host only, authenticated from the user's keyring |
| `qmllint` | `/usr/lib64/qt6/bin/qmllint`, host |

Directories that both sides can see, under `/home/roberto/.cache/` or `/tmp` on the host — never the sandbox `/tmp`, which the host cannot read:

| | |
|---|---|
| qmake build | `/tmp/emu65build6` |
| CMake build | `/tmp/emu65build6-cmake` |
| run directory | `/tmp/emu65run`, holding symlinks to `qml/` and `res/` |

`kernel.yama.ptrace_scope` is `1`, so `gdb -p` cannot attach to a running process. Start the program under gdb instead.

---

## `t450`

openSUSE Tumbleweed.

**The editor is a Flatpak**, same setup as `aio`: the shell starts inside the `org.freedesktop.Sdk` 26.08 runtime sandbox. The host toolchain is not visible from inside. Reach it with `flatpak-spawn --host`:

```sh
flatpak-spawn --host sh -lc 'qmake6 --version'
```

The host environment is not inherited; variables set for this session (including the GitHub token) do not cross. Anything launched with `flatpak-spawn` runs with the user's own credentials unless passed explicitly.

| | |
|---|---|
| Qt 6 | 6.12.0, `qmake6` on the host, headers under `/usr/lib64` |
| CMake | 4.5.1 |
| cc65 | `ca65` on the host at `/usr/local/bin/ca65` |
| `gh` | 2.105.0 on the host at `/usr/bin/gh`, not authenticated (`gh auth status` reports no logged-in host) |
| `qmllint` | `/usr/bin/qmllint`, host |
| `secret-tool` | `/usr/bin/secret-tool` (libsecret-tools), present both inside the sandbox and on the host |

The scoped GitHub PAT this session needs in `GH_TOKEN` is stored in the user's keyring under attributes `service=claude-code account=github`. Retrieve it with:

```sh
secret-tool lookup service claude-code account github
```

The lookup works both from inside the sandbox and from the host, so `.claude/settings.local.json` can populate `GH_TOKEN` from this call without having to write the token in plaintext anywhere. This is the preferred path over the plaintext token the repository's `doc/STATUS.md` currently warns about.

Build and run directories (create on first use; use host `/tmp`, not sandbox `/tmp`):

| | |
|---|---|
| qmake build | `/tmp/emu65build6` |
| CMake build | `/tmp/emu65build6-cmake` |
| run directory | `/tmp/emu65run`, holding symlinks to `qml/` and `res/` |

---

## Template for a new machine

```markdown
## `<hostname>`

<distribution>.

<How the editor runs: natively, in a container, as a Flatpak. If it is sandboxed,
say how to reach the host and whether the environment is inherited.>

| | |
|---|---|
| Qt 6 | <version, how it is invoked> |
| CMake | <version> |
| cc65 | <present or not> |

<Build, run and scratch directories.>

<Anything that will surprise the next session: kernel settings, missing tools,
different paths, logging that goes somewhere unexpected.>
```
