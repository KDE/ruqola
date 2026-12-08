# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working
with code in this repository.

## Project

Ruqola is a [Rocket.Chat](https://www.rocket.chat/) desktop client for
KDE, built on Qt 6 and KDE Frameworks 6 (minimum versions:
`QT_REQUIRED_VERSION` and `KF_MIN_VERSION` in the top-level
`CMakeLists.txt`). Maintainer: Laurent Montel.

## Build, test, run

The canonical build uses CMake presets (defined in `CMakePresets.json`).
Builds go into `build-<presetName>/` next to the source tree:

```bash
cmake --preset dev && cmake --build --preset dev  # Debug + compile_commands
cmake --preset dev-mold                           # Debug + mold linker
cmake --preset dev-clang                          # Debug with clang
cmake --preset asan                               # address+undefined sanitizers
cmake --preset unity                              # CMake UNITY (faster compile)
cmake --preset release                            # Release, no tests
cmake --preset profile                            # RelWithDebInfo
cmake --preset coverage                           # Debug + BUILD_COVERAGE
cmake --preset clazy                              # clazy static analysis
cmake --preset ftime-trace                        # clang -ftime-trace builds
cmake --preset check-cmake                        # strict CMake warnings
```

With CMake ≥ 4.5 the installed ECM can make configure fail with a
`non-target-directive` error; add `-Wno-error=non-target-directive`.

Tests are CTest-driven; sources live next to the code in `autotests/`
subdirectories (one per library). Run all tests for a preset:

```bash
ctest --preset dev
ctest --preset dev -R <pattern>     # filter by test name
ctest --preset dev -V               # verbose
```

Test presets exist for `dev`, `asan`, `unity` and `coverage`. If
`LD_LIBRARY_PATH` points at an installed Ruqola, tests load that stale
`libruqolacore` instead of the fresh build (bogus crashes after header
changes). Prefix it first:

```bash
export LD_LIBRARY_PATH=$PWD/build-dev/bin:$LD_LIBRARY_PATH
QT_QPA_PLATFORM=offscreen ctest --preset dev
```

A single autotest binary can also be run directly from `build-dev/bin/`
(e.g. `./build-dev/bin/accountmanagertest`). The `tests/` directory at
the top level contains interactive GUI test programs (not CTest tests).

Install prefix defaults to `$KF6`. ASAN suppressions:
`LSAN_OPTIONS=suppressions=../sanitizers.supp ./bin/<test>`.

## Pre-commit hooks

`pre-commit` is auto-installed by CMake when configuring from a git
checkout (it looks for `prek` first, then `pre-commit`). The project
ships its own clang-format config used by the hook:
`.clang-format-pre-commit` (the hook is invoked with
`--style=file:.clang-format-pre-commit`, not the editor-facing
`.clang-format`). Other hooks: codespell, gersemi (CMake formatter),
markdownlint-cli2, shfmt, shellcheck, ruff/ruff-format, plus the
standard whitespace/XML/YAML/JSON checks.

If hooks are missing, `pre-commit install -f` (see
`README-pre-commit.md`).

## Architecture

The codebase is split into layered libraries under `src/`, plus plugins
and the application executable:

- **`src/rocketchatrestapi-qt/`** → `librocketchatrestapi-qt` — REST API
  client. One `QObject`-based job class per Rocket.Chat REST endpoint
  (grouped into subdirs like `channels/`, `users/`, `rooms/`, `chat/`,
  `e2e/`, `subscriptions/`…). Knows nothing about Ruqola's domain
  model. Compiled as a CMake UNITY build, so its sources are missing
  from `build-dev/compile_commands.json`: run clang-tidy over the
  `Unity/unity_N_cxx.cxx` TUs with a `src/` header filter instead.
- **`src/core/`** → `libruqolacore` — domain layer: account state,
  models (`model/`), local SQLite database (`localdatabase/`),
  DDP/WebSocket client (`ddpapi/`), authentication
  (`authenticationmanager/` with DDP and REST variants), caches, emoji,
  OTR/E2E, etc. Central type is `RocketChatAccount` (one per server).
  Process-wide singleton is `Ruqola` (`ruqola.h`), which owns the
  `AccountManager`. `mcpserver/` holds the MCP tools (list rooms, send
  reactions, search messages…) exposed to AI clients, built only when
  `HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL` is set.
- **`src/widgets/`** → `libruqolawidgets` — QWidget-based UI: main
  window, room/channel views, dialogs (`administratordialog/`,
  `configuredialog/`, …), delegates, etc.
- **`src/plugins/`** — runtime-loaded plugins:
  - `authentication/` (password, google, github, gitlab,
    personalaccesstoken)
  - `textplugin/` (aitext, sharetext, webshortcut)
  - `toolsplugin/` (autogeneratetext, grabscreen, aiactions)
- **`src/apps/`** → the `ruqola` executable (`main.cpp`) and the
  `e2ekeytool` helper.

Optional integrations are gated by `#cmakedefine01` macros in
`config-ruqola.h.in`, driven by CMake options in the top-level
`CMakeLists.txt`. Option → macro tested in code:

- `USE_DBUS` → `WITH_DBUS` (Linux default; otherwise
  `KDSingleApplication`)
- `OPTION_USE_E2E_SUPPORT` → `USE_E2E_SUPPORT` (requires OpenSSL)
- `OPTION_USE_PLASMA_ACTIVITIES` → `HAVE_ACTIVITY_SUPPORT`
- `OPTION_ADD_OFFLINE_SUPPORT` → `ADD_OFFLINE_SUPPORT`
- `OPTION_ADD_AUTOGENERATETEXT` → `HAVE_TEXT_AUTOGENERATE_TEXT`
- `OPTION_ADD_AUTOGENERATETEXT_MCP_PROTOCOL` →
  `HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL` (plus `HAVE_MCP_*` feature
  checks)
- `OPTION_USE_SIZEHINT_CACHE_SUPPORT` → `USE_SIZEHINT_CACHE_SUPPORT`
- `OPTION_USE_ROUNDED_RECT_PIXMAP` → `USE_ROUNDED_RECT_PIXMAP`
- `OPTION_DISABLE_NETWORKMANAGER` / KF6NetworkManagerQt →
  `HAVE_NETWORKMANAGER`
- KF6UserFeedback → `HAVE_KUSERFEEDBACK`
- ktextaddons features → `HAVE_TEXT_TRANSLATOR`, `HAVE_TEXT_TO_SPEECH`,
  `HAVE_SPEECH_TO_TEXT`, `HAVE_TEXT_AUTOCORRECTION_WIDGETS`,
  `HAVE_TEXT_CUSTOM_EDITOR`

Code must `#include "config-ruqola.h"` and use `#if MACRO` (the macros
are always defined to 0 or 1, so `#ifdef` is wrong).

Network transport: the live connection uses **DDP over WebSocket**
(`src/core/ddpapi/`, on top of `abstractwebsocket`/`ruqolawebsocket`)
for realtime events; one-off operations use the REST API library. A
`RocketChatBackend` per account wires both together.

## Conventions

- C++ style: WebKit base with project tweaks (see `.clang-format`) —
  4-space indent, 160-column lines, Linux braces. `clang-tidy` config in
  `.clang-tidy` (most `bugprone-*`, `performance-*`, `readability-*`
  enabled with documented exceptions).
- `-DQT_NO_CONTEXTLESS_CONNECT` is set globally — all `QObject::connect`
  calls must pass a context object.
- Clang builds add `-Wshadow` (not enabled for GCC; see CMakeLists
  comment).
- No header may declare `using namespace Qt::Literals::StringLiterals;`
  at global scope; each `.cpp` using `_s`/`_L1`/`_ba` declares it
  itself.
- Logging categories are exported via `ECMQtDeclareLoggingCategory` to
  `ruqola.categories`.

## Release procedure

See `README-RELEASE.md`: bump `RUQOLA_RELEASE_VERSION` (`yy.MM.dd`)
and flip `RUQOLA_STABLE_VERSION` in the top-level `CMakeLists.txt`,
then update versions in `sysadmin/repo-metadata` and
`sysadmin/ci-utilities`. The "version too old" check now comes from
ktextaddons (`TextAddonsWidgets::NeedUpdateVersionUtils`, used in
`ruqolamainwidget.cpp`) and is fed by `RUQOLA_RELEASE_VERSION`; the old
`src/widgets/needupdateversion/` directory no longer exists.
