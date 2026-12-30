<!-- SPDX-License-Identifier: MIT -->
# Changelog

## Source packaging revision — unreleased

- Keep human diagnostics and machine values in deterministic en_US/C categories
  while retaining UTF-8 character handling; session locales and LANGUAGE no
  longer translate missing-catalogue errors. Add error-path locale regressions.

- Migrate reviewed first-party source to MIT, add license authority and source
  distribution checks, and retain the existing catalogue/action contracts.

## 0.2.0-alpha.4

- Replace `Alt+Space` with release-only left/right bare `Super` context-menu bindings.
- Keep all existing `Super` combinations and application-owned context keys available.
- Group both physical Super keys into one visible guide row.

## 0.2.0-alpha.3

- Select exactly one same-UID Quickshell process through bounded `/proc` identity checks.
- Dispatch fixed Quickshell methods with `qs ipc --pid PID` so accepted package instances remain reachable.
- Keep the executable, subcommand, target and method compile-time fixed; only the validated numeric PID is observed at runtime.

## 0.2.0-alpha.2

- Use the native Hyprland Lua `left`, `right`, `up` and `down` direction values for guide-triggered window swaps.
- Add exact fixed-argv regression coverage for all four swap actions.

## 0.2.0-alpha.1

- Replace view-only `synapse.shortcuts/v1` with operational `synapse.shortcuts/v2`.
- Add a 63-entry compile-time opaque action registry and `invoke ACTION_ID`.
- Keep catalogue labels and chords non-executable; run only absolute fixed argv.
- Make console output deterministic `en_US` and expose stable GUI label keys.
- Expand the catalogue from 38 to 68 records.
- Add pseudo-window, scratchpad, window-cycle, twelve keyboard-resize and eleven extended media bindings.
- Raise bounded catalogue limits to 128 entries and 128 KiB.

## 0.1.0-alpha.2

- Add `Alt+Space` for the classic active-window context menu.
- Add discoverable `Super` plus primary/secondary mouse-drag bindings for moving and resizing tiled or floating windows.

## 0.1.0-alpha.1

- Add bounded Italian/en-US text and `synapse.shortcuts/v1` JSON listing.
- Add normalized duplicate-chord audit with `synapse.shortcuts.audit/v1`.
- Define the conflict-free Omarchy-compatible Synapse Alpha 1 catalogue.
- Mark dedicated fullscreen and vertical parent/child navigation as explicit Synapse semantic differences.
- Keep catalogue rows non-executable and reject unsafe test-data overrides.
