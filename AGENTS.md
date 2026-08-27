# Synapse Shortcuts agent contract

- The authoritative runtime is C17 and links released `libsynapse-core`; do not
  copy shared core source.
- The CLI is useful without Wayland and exposes exact-major text and JSON
  contracts. Human text supports complete Italian and deterministic en-US.
- Shortcut data is declarative and non-executable. Chords, labels, categories
  and compatibility annotations must never become commands.
- The Alpha 1 guide is view-only. It must not dispatch, synthesize or
  shell-evaluate a selected binding.
- Input is bounded to 64 KiB, 64 entries and fixed field/string limits. Reject
  malformed, duplicate, oversized and control-character data.
- `SYNAPSE_SHORTCUTS_DATA` is accepted only when
  `SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1`; production uses the installed immutable
  catalogue.
- Normalize modifier ordering and case before conflict detection. Alternative
  actions may share a label, but no two entries may claim the same chord.
- Keep classic Omarchy compatibility explicit: `same`, `alternative`,
  `synapse-semantic` or `synapse-extension`. Synapse-specific differences are
  visible rather than silently redefining classic muscle memory.
- Pass GCC, Clang, ASan/UBSan, analyzer, hostile fixture, package-layout and
  exact x86-64-baseline gates before packaging or deployment.
