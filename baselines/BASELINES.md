# Frozen published-method reference union

The public quality gate contains the nondominated union of three published
sources:

1. classic terminal-only Star, RMST, PD, BRBC, and KRY from the pinned SALT
   baseline;
2. the official PD-Rev/PD-II author implementation at
   `a1=a2=0.05,0.10,...,0.95`, flipping distance 2, with HVW/DAS disabled;
3. the official 2023 PDRev-based MSPD/MSS implementation over
   `alpha={0.0,0.1,...,1.0}`, `kappa={1,2,3,4}` and
   `lambda={1,2,3,4}`, exported immediately before HVW/DAS Steinerization.

All coordinates were translated by a common per-instance offset before being
passed to legacy author code; this preserves every Manhattan distance.  Every
returned parent array was independently checked for terminal count,
connectivity, acyclicity, root reachability, total length, and maximum root
path.  Only one tree per nondominated `(L,R)` point was frozen.

The checked-in `evaluation/pdii_portfolios.json` and
`evaluation/mspd_mss_portfolios.json` retain each recent method's full
per-case Pareto frontier for direct comparisons. The combined
`evaluation/baseline_portfolios.json` contains only the nondominated union of
the three published sources. Counts are regenerated from these files rather
than copied from the earlier internal comparison.

The separate `evaluation/internal_predecessor_union.json` adds the
Environment-04 incumbent developed within this project. It is retained for an
appendix stress test only; it is not an external baseline and is not part of
the main quality gate.

## Author-code fidelity

PD-Rev revision:
`dd1de4cc1c8861a9c9788ee146d51aacf35b5c7c` (BSD-3-Clause).

MSPD revision:
`1407a2605a13a21398f44c628965f0119efd7303` (BSD-3-Clause).

The MSPD terminal adaptation makes only two semantic changes: it skips
`doSteiner_HoVW()` and `fix_max_dc()` after the author PD construction.  Its
parent array is otherwise produced by the author algorithm.  Portability
changes replace the obsolete unused `tr1/unordered_map` header and provide a
single-thread OpenMP include shim.  The supplied binaries are macOS arm64
single-thread quality-reference builds; they must not be used for cross-paper
runtime claims.

Every frozen parent array and stored objective pair is independently
remeasured by the evaluator before comparison.
