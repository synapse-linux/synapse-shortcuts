<!-- SPDX-License-Identifier: MIT -->
# synapse-shortcuts

[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

First-party C17 shortcut catalogue, normalized conflict auditor, and opaque trusted-action dispatcher for Synapse Linux (`0.2.0-alpha.4`).

`synapse-shortcuts` maintains a package-owned declarative keybinding catalogue (`data/defaults.tsv`), detects duplicate chords deterministically across modifier ordering and case, and dispatches only compile-time fixed absolute `argv` commands from `src/actions.c` via opaque `actionId` identifiers. Console presentation and system diagnostics remain deterministic `en_US` regardless of session locale; JSON payloads remain locale-neutral.

## Features

- **Declarative, non-executable catalogue** — 69 package-owned records grouped into 64 visible guide rows and 63 compile-time trusted action IDs, bounded to 128 entries and 128 KiB.
- **Opaque action dispatch boundary** — `synapse.shortcuts/v2` exposes `actionId` and `labelKey` only (no shell text, dispatcher expressions, or executable paths); `invoke ACTION_ID` executes fixed absolute `argv` through `posix_spawn`.
- **Fail-closed conflict auditing** — normalizes modifier ordering and case; `list` fails closed on conflicts (exit `1`), while `audit` emits `synapse.shortcuts.audit/v2` and exits `4` with conflicting record pairs.
- **Explicit Omarchy compatibility** — classifies every entry as `same`, `alternative`, `synapse-semantic`, or `synapse-extension` without repurposing chords for absent providers.
- **Exact same-UID Quickshell IPC** — scans at most 32,768 `/proc` entries and dispatches `qs ipc --pid PID` only when exactly one same-UID Quickshell instance matches an allowlisted executable path.
- **Bare-`Super` context menu boundary** — maps release-only left/right `Super` to `window.context-menu` while preserving existing `Super` combinations and application-owned `Alt+Space`, `Shift+F10`, and Menu keys.
- **Deterministic `en_US` CLI** — enforces `LC_ALL=C` and `LC_CTYPE=C.UTF-8` so terminal output, `--help`, `--version`, and `strerror` diagnostics do not vary with `LANG` or `LANGUAGE`.

## Quick Start

### Prerequisites

- C17 compiler (`gcc` or `clang`) and `pkg-config`
- Released `libsynapse-core` development headers and library (`synapse-core`)
- Python 3 and Bash (for `make test`)

### Build, Test, and Install

```sh
make
make test
make DESTDIR="$pkgdir" PREFIX=/usr install
```

### Common Commands

```sh
synapse-shortcuts list
synapse-shortcuts list --format json
synapse-shortcuts list --query scratchpad
synapse-shortcuts audit --format json
synapse-shortcuts invoke window.close --format json
```

## Documentation

- **[User Manual](docs/usermanual/index.adoc)** — CLI usage, conflict resolution (exit code `4`), `defaults.tsv` format, Omarchy compatibility tags, and troubleshooting.
- **[Architecture (arc42)](docs/arc42/arc42-template.adoc)** — C4 views, ADRs, quality requirements, technical risks/debt, glossary, and appendices indexing [architecture notes](docs/architecture.md), [JSON contracts](docs/json-contracts.md), [license authority](docs/LICENSE-AUTHORITY.md), [changelog](CHANGELOG.md), and [agent contract](AGENTS.md).

## Contributing

Follow the repository engineering and safety rules in [AGENTS.md](AGENTS.md). Every source, catalogue, and documentation change must preserve the non-executable catalogue boundary, bounded inputs, deterministic `en_US` CLI presentation, and MIT SPDX headers.

## License

First-party source is licensed under the [MIT License](LICENSE). See [docs/LICENSE-AUTHORITY.md](docs/LICENSE-AUTHORITY.md) for provenance, contributor authority, and external dependency boundaries.
