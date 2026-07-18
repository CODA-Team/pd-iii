# Immutable C++ solver interface

The solver is an executable accepting:

```text
--mode certified|fast|balanced|quality
```

It reads exactly one JSON object from stdin:

```json
{"id":"case","terminals":[[0,0],[4,2]],"max_trees":64}
```

It writes exactly one JSON object to stdout:

```json
{"trees":[{"tag":"quality-last","parent":[-1,0]}]}
```

Each parent array must describe a rooted tree over the supplied terminals only,
with root 0.  Diagnostics go to stderr.  Output must be deterministic for the
same input, build, and mode.

`quality` is evaluated against the frozen published-method union. All four
modes are profiled for validity and runtime on the scaling dataset. Modes must
represent genuine runtime/quality tradeoffs rather than aliases.
`provably-good` is retained as a backward-compatible alias for `certified`;
new commands and prose should use `certified`.
