<!-- SPDX-License-Identifier: MIT -->
# synapse-shortcuts

First-party source is MIT. See [license authority](docs/LICENSE-AUTHORITY.md).
CLI presentation, including system error diagnostics, is deterministic `en_US`
regardless of session locale. Machine values remain locale-neutral and character
handling remains UTF-8.

First-party C17 shortcut catalogue, conflict auditor and opaque trusted-action dispatcher for Synapse Linux.

```sh
synapse-shortcuts list
synapse-shortcuts list --format json
synapse-shortcuts list --query scratchpad
synapse-shortcuts audit --format json
synapse-shortcuts invoke window.close --format json
```

Version `0.2.0-alpha.4` provides the operational boundary needed by an Omarchy-style searchable keybinding guide and the independent Synapse window context menu:

- 69 package-owned shortcut records, grouped into 64 visible guide rows;
- 63 compile-time trusted action IDs;
- `synapse.shortcuts/v2` catalogue JSON;
- `synapse.shortcuts.invoke/v1` results;
- direct fixed argv only, with no shell or command text in catalogue data;
- exact same-UID Quickshell discovery and `qs ipc --pid PID` dispatch;
- bare left or right `Super` release opens the context menu while `Super` combinations retain their meanings;
- deterministic `en_US` console presentation and stable GUI label keys.

The catalogue follows pinned Omarchy vocabulary when the same bounded capability exists. Differences remain explicit:

- `Super+F` invokes guarded dedicated-workspace fullscreen;
- `Super+Ctrl+Up/Down` navigates the Synapse parent/child topology;
- bare `Super` opens the independent bounded active-window context provider;
- `Alt+Space`, `Shift+F10` and Menu remain application-owned or unassigned;
- unavailable providers do not claim classic chords merely to fill the guide.

This version adds the previously missing pseudo-window, scratchpad, window-cycle, twelve keyboard-resize and eleven extended media bindings. Alternative chords share a trusted action ID and may be presented on one guide row.

## Trust boundary

`data/defaults.tsv` contains display metadata and opaque action IDs only. It cannot introduce executable paths, dispatcher expressions or arguments. Every accepted action ID must exist in `src/actions.c`, where its absolute argv is compile-time data.

The GUI may pass one validated action ID to:

```text
synapse-shortcuts invoke ACTION_ID --format json
```

The C core revalidates that the ID is both registered and present in the immutable catalogue before dispatch. Unknown IDs fail closed.

## Conflict policy

Chord comparison ignores modifier order and case. Duplicate normalized chords make `list` fail closed and make `audit` return exit 4 with explicit records. Classic chords whose compatible providers are absent remain unbound rather than being repurposed.

## Build

```sh
make
make test
make DESTDIR="$pkgdir" PREFIX=/usr install
```

A released `libsynapse-core` development package is required.
