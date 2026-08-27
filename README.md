# synapse-shortcuts

First-party C17 shortcut catalogue and conflict auditor for Synapse Linux.

```sh
synapse-shortcuts list
synapse-shortcuts list --format json --locale it-IT
synapse-shortcuts list --query desktop
synapse-shortcuts audit --format json
```

The Alpha 2 catalogue follows the pinned Omarchy shortcut vocabulary where the
corresponding Synapse capability exists. Differences are explicit:

- `Super+F` invokes guarded dedicated-workspace fullscreen;
- `Super+Ctrl+Up/Down` navigates the Synapse parent/child topology;
- `Alt+Space` opens the independent classic active-window context menu;
- `Super` plus primary/secondary mouse drag moves/resizes windows;
- unavailable providers do not claim classic chords merely to fill the guide.

The guide is deliberately view-only. Labels and selected rows never become
commands. The graphical overlay consumes `synapse.shortcuts/v1`, rejects unknown
majors and performs bounded presentation-only filtering.

## Conflict policy

Chord comparison ignores modifier order and case. Duplicate normalized chords
make `list` fail closed and make `audit` return exit 4 with explicit records.
Aliases use different chords and remain separate catalogue rows.

Classic chords reserved for future compatible providers remain unbound rather
than being repurposed. In particular, Alpha 2 does not claim `Super+V`,
`Super+L`, `Super+Shift+E`, `Super+Tab` or workspace-move chords until their
bounded Synapse actions exist.

## Build

```sh
make
make test
make DESTDIR="$pkgdir" PREFIX=/usr install
```

A released `libsynapse-core` development package is required.
