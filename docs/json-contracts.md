<!-- SPDX-License-Identifier: MIT -->
# JSON contracts

## `synapse.shortcuts/v2`

Produced by `synapse-shortcuts list --format json`.

Top-level fields:

- `schema`: exactly `synapse.shortcuts/v2`;
- `source`: `synapse-defaults/v2`;
- `query`: bounded query, possibly empty;
- `count`: returned records, 0–128;
- `items`: bounded package-owned rows;
- `semantics`: execution and coverage declarations.

Each item contains:

- bounded stable `id` and `category`;
- display `chord`;
- locale-neutral `labelKey` and deterministic `defaultLabel` (`en_US` fallback);
- `compatibility`: `same`, `alternative`, `synapse-semantic` or `synapse-extension`;
- opaque `actionId`;
- `available=true` and `executable=true`.

`semantics.liveOverridesIncluded=false`, `selectionExecutable=true`, `dispatchBoundary="opaque-action-id"` and `maxItems=128` are normative. No executable path, dispatcher or argv appears in this document.

## `synapse.shortcuts.audit/v2`

Produced by `synapse-shortcuts audit --format json`.

It contains `itemCount`, `conflictCount`, `declaredDifferenceCount`, `trustedActionCount`, a bounded `conflicts` array and `approved`. Each conflict names the display chord and two stable catalogue IDs. Audit exits 4 when conflicts exist.

## `synapse.shortcuts.invoke/v1`

Produced after a successful:

```text
synapse-shortcuts invoke ACTION_ID --format json
```

Shape:

```json
{"schema":"synapse.shortcuts.invoke/v1","actionId":"window.close","dispatched":true}
```

The ID must be syntactically valid, compile-time registered and referenced by the active immutable catalogue. Unknown IDs return exit 3. Invalid CLI/test-root input returns exit 2. Spawn, timeout or child failure returns exit 1. Failures emit no success JSON.
