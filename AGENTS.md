<!-- SPDX-License-Identifier: MIT -->
# Synapse Shortcuts agent contract

- The authoritative runtime is C17 and links released `libsynapse-core`; do not copy shared core source.
- The CLI is useful without Wayland. Human console output is deterministic `en_US`; JSON identifiers remain locale-neutral.
- Shortcut catalogue data is declarative and non-executable. Chords, labels, categories and compatibility annotations must never become commands.
- Operational selection uses only a bounded opaque `actionId` accepted by a compile-time C registry. The catalogue cannot add executable commands or paths.
- Action execution uses absolute fixed direct argv. Never use a shell, `eval`, `system`, `popen`, `posix_spawnp`, environment-selected executables or labels as commands.
- JSON consumers must reject unknown major versions. `synapse.shortcuts/v2` declares `dispatchBoundary=opaque-action-id`; invocation results use `synapse.shortcuts.invoke/v1`.
- Input is bounded to 128 KiB, 128 catalogue entries and fixed field/string limits. Reject malformed, duplicate, oversized, unknown-action and control-character data.
- `SYNAPSE_SHORTCUTS_DATA` is accepted only when `SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1`; production uses the installed immutable catalogue.
- Action executable roots may be redirected only with both `SYNAPSE_SHORTCUTS_ALLOW_TEST_ACTIONS=1` and a bounded absolute `SYNAPSE_SHORTCUTS_TEST_ROOT`.
- Normalize modifier ordering and case before conflict detection. Alternative actions may share one compiled action id, but no two entries may claim the same chord.
- Keep classic Omarchy compatibility explicit: `same`, `alternative`, `synapse-semantic` or `synapse-extension`. Synapse-specific differences are visible rather than silently redefining classic muscle memory.
- Providers that do not exist remain reserved; do not bind their classic chords to unrelated actions.
- Pass GCC, Clang, ASan/UBSan, analyzer, hostile fixture, action-registry, package-layout and exact x86-64-baseline gates before packaging or deployment.
