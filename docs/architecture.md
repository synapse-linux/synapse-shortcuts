<!-- SPDX-License-Identifier: MIT -->
# Architecture

`synapse-shortcuts` separates four concerns:

1. `data/defaults.tsv` is a bounded declarative catalogue containing no command text;
2. the C17 core validates, normalizes, searches and audits the catalogue;
3. `src/actions.c` maps opaque IDs to compile-time absolute direct argv;
4. Quickshell consumes versioned JSON and can request only one validated opaque ID.

## Operational guide boundary

The pinned Omarchy guide is searchable, 800×500, keyboard-navigable and operational. Synapse reproduces that interaction without accepting live compositor output as executable data.

`synapse.shortcuts/v2` carries `actionId` and `executable=true` for every package-owned row and declares:

```json
{
  "selectionExecutable": true,
  "dispatchBoundary": "opaque-action-id",
  "liveOverridesIncluded": false,
  "maxItems": 128
}
```

QML never receives a dispatcher, argv, executable path or command fragment. It passes a syntactically bounded ID to a fixed `synapse-shortcuts invoke` argv. The C core rejects IDs absent from either the compiled registry or immutable catalogue.

## Action execution

Each action owns one or two fixed commands. Commands use absolute paths and `posix_spawn`; standard output/error is suppressed at the child boundary so child text cannot corrupt JSON. Short control actions are waited for with a five-second bound. Long-lived application windows are detached.

Quickshell IPC scans at most 32,768 numeric `/proc` entries, requires the process UID to equal the caller UID, accepts only fixed Quickshell executable paths, and fails unless exactly one process matches. The validated decimal PID is passed to fixed `qs ipc --pid PID call synapse METHOD` argv; the target and method remain compile-time data.

The independent context menu is bound by the compositor to release-only `Super_L` and `Super_R` chords. The release flag is compositor-owned rather than simulated by the C dispatcher. Existing `Super` combinations remain distinct bindings, while `Alt+Space`, `Shift+F10` and Menu are not consumed by this package.

No action uses a shell, `system`, `popen`, `exec` text from data, `PATH` lookup or environment-selected executable. Test executable roots and PID fixtures require a separate explicit opt-in and are unavailable in production.

## Catalogue limits

Catalogue loading is capped at 128 KiB and 128 entries. IDs, label keys, categories, compatibility values, action IDs and chords have fixed limits; labels reject control characters and malformed UTF-8. Test-data path overrides require an explicit opt-in and a bounded absolute path.

The first v2 release still describes package-owned defaults rather than live user overrides. Dynamic compositor introspection can be added only as non-executable observation or through a separately reviewed signed mapping to existing registry IDs.
