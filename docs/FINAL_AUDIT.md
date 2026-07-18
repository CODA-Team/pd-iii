# Final audit

## Tree and arithmetic correctness

- The solver emits rooted parent arrays over the supplied terminals only.
- The independent Python evaluator rejects cycles, invalid indices,
  disconnection, duplicate topologies, duplicate metrics, and internal Pareto
  domination.
- Edge, path, length, and radius calculations use `__int128` on the signed
  64-bit fast path.
- Comparison, selection-area, and certificate products use
  `boost::multiprecision::cpp_int`.
- The 26-test suite covers exact oracles, random properties, determinism,
  truncation, malformed input, signed-64-bit boundaries, wide-coordinate
  fallback, and factor-two certificates.

## Certificate boundary

Only `certified` carries the universal guarantee
`L <= 2M, R <= 2Delta`, and only for distinct signed-64-bit coordinate
terminals. Wider coordinates are rejected explicitly in that mode. The three
empirical modes do not inherit this universal claim.

## Leakage and fairness

- The solver contains no public case identifier or coordinate signature.
- Request IDs and unrelated metadata do not affect dispatch.
- Baseline parent arrays are used only by the external evaluator and are not
  linked or embedded in the solver.
- All baseline parents and stored `(L,R)` values are independently remeasured.
- Recent baseline parameter sweeps and terminal-only adaptations are disclosed
  under `baselines/`.
- The main reference contains published methods only: the classic union,
  PD-II, and terminal-export MSPD/MSS. Environment-04 appears only in the
  separately labeled internal predecessor stress test.

## Reproducibility

- `make clean all test` passes 26/26 tests.
- The public quality checker reports zero failures and regressions for quality
  mode.
- All 50 held-out cases and all 360 scaling invocations are valid.
- Raw data record commands, inputs, stdout, stderr, exit codes, wall time, and
  per-process peak RSS where supported.
- CSV and Markdown tables are generated only from `results/raw/`.
- No encryption, signature, or checksum gate is required to build or run the
  repository.

## Formalization boundary

`formal/` contains only the completed Basic, Parity, and Gcd Lean source.
Incomplete approximation, lower-bound, and NP-completeness proofs are omitted.
The formal snapshot is not part of the C++ experiment contract, and the main
results are not claimed as formally verified.

## Remaining limitations

- `__int128` requires a GCC/Clang-family compiler.
- Empirical claims apply only to the checked-in benchmark datasets.
- No comparable same-machine baseline runtime is available, so no runtime
  ratio against PD-II or MSPD/MSS is claimed.
