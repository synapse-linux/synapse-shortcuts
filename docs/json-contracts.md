# JSON contracts

## `synapse.shortcuts/v1`

Produced by `synapse-shortcuts list --format json`.

Top-level fields:

- `schema`: exactly `synapse.shortcuts/v1`;
- `locale`: `it-IT` or `en-US`;
- `source`: `synapse-defaults/v1`;
- `query`: bounded presentation query, possibly empty;
- `count`: number of returned rows, 0–64;
- `items`: bounded rows;
- `semantics`: non-execution and coverage declarations.

Each item contains bounded `id`, `category`, localized `categoryLabel`, display
`chord`, localized `label`, `compatibility` and `available=true`.
Compatibility is one of `same`, `alternative`, `synapse-semantic` or
`synapse-extension`.

`semantics.viewOnly=true`, `selectionExecutable=false` and
`liveOverridesIncluded=false` are normative in v1.

## `synapse.shortcuts.audit/v1`

Produced by `synapse-shortcuts audit --format json`.

It contains `itemCount`, `conflictCount`, `declaredDifferenceCount`, a bounded
`conflicts` array and `approved`. Each conflict names the display chord and the
two stable ids that claimed its normalized signature. Audit exits 4 when
conflicts exist.
