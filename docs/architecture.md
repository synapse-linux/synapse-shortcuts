# Architecture

`synapse-shortcuts` separates four concerns:

1. `data/defaults.tsv` is bounded, declarative and non-executable;
2. the C17 core validates, normalizes, localizes and audits the catalogue;
3. JSON is the only graphical integration contract;
4. Quickshell owns search, selection and drawing but cannot execute rows.

The first release describes package-owned Synapse defaults. It does not claim
to include user overrides or dynamically inspect a running compositor. The JSON
field `semantics.liveOverridesIncluded` therefore remains `false`.

This is intentionally narrower than Omarchy's menu, which can dispatch a
selected live Hyprland binding. Synapse first preserves the guide's discoverable
searchable presentation without turning labels or compositor output into an
execution surface. A later live-binding provider would need a separate bounded
schema and opaque registered action ids.

Catalogue loading is capped at 64 KiB and 64 entries. IDs, categories,
compatibility values and chords have fixed limits; labels reject control
characters. Test-data path overrides require an explicit opt-in and an absolute
bounded path.
