# HP-RCRST

HP-RCRST (Height-Partition RCRST; formerly called PD-III in the internal
research record) is a deterministic C++20 solver for the terminal-only
rectilinear cost–radius spanning-tree problem (RCRST). It is packaged so the
solver, tests, public benchmark, checker, recent baselines, completed Lean
files, and paper-facing raw data can be reproduced from one repository.

## Problem

The input is a set of distinct integer-coordinate terminals
`v[0], …, v[n-1]`; terminal `0` is the root. An output is a rooted spanning
tree over those terminals only. With Manhattan edge length, HP-RCRST reports a
Pareto portfolio for:

- `L`: total tree length;
- `R`: maximum tree-path distance from root `0` to any terminal.

Steiner vertices are not allowed, and overlapping geometric realizations do
not share length.

## Research conditions

The `prompts/` directory contains the released task specifications for five
independent investigations, numbered 01 through 05. All five used OpenAI
GPT-5.6 Sol in Codex with ultra reasoning effort. The model setting was held
fixed; the task objective and information boundary changed between
conditions.

These files specify what each investigation was asked to do and allowed to
inspect. They are not complete model transcripts or worklogs. This repository
also omits private reference copies, unfinished formalizations, exploratory
programs that were not retained for reproduction, and full environment
images.

## Build and test

Requirements:

- a GCC- or Clang-family compiler with C++20, `__int128`, and Boost
  Multiprecision headers;
- Python 3.9 or newer for tests and experiment orchestration;

```sh
make
make test
```

The build is portable and does not use `-march=native`.

## Run one instance

The executable reads one JSON object from standard input and writes one JSON
object to standard output:

```sh
printf '%s\n' \
  '{"id":"demo","terminals":[[0,0],[4,2],[-3,5]],"max_trees":64}' |
  build/rcrst --mode quality
```

The response contains one to `max_trees` entries:

```json
{"trees":[{"tag":"...","parent":[-1,0,0]}]}
```

Each parent array is a complete rooted tree. Diagnostics, when requested with
`--diagnostics`, go to standard error and do not alter the portfolio.

## Modes

| Mode | Purpose |
|---|---|
| `certified` | Polynomial-time certified portfolio using a dense Prim MST, the star, and MST height partitions |
| `fast` | Low-latency empirical portfolio |
| `balanced` | Stronger small-instance search with a practical time/quality balance |
| `quality` | Strongest empirical portfolio used by the public 28-case gate |

For distinct terminals whose coordinates fit signed 64-bit integers,
`certified` always returns a tree satisfying

```text
L <= 2 M
R <= 2 Delta
```

where `M` is the exact terminal MST length and `Delta` is the maximum direct
root distance. Edge, path, and tree totals use `__int128`; potentially wider
comparison products use `boost::multiprecision::cpp_int`. This certified mode
rejects wider coordinate tokens explicitly. The empirical modes accept them
through the documented arbitrary-precision star fallback.

Only `certified` carries the universal factor-two guarantee. Claims about
`fast`, `balanced`, and `quality` are empirical and apply only to the
benchmarks checked into this repository.

The legacy spelling `--mode provably-good` remains an exact alias for
`--mode certified`.  Frozen raw result files retain the old mode key and
construction-tag prefix so their recorded provenance and checksums are not
rewritten.

## Reproduce the public experiments

Run the independent quality gate:

```sh
make quality-gate
```

Export every machine-readable result used for tables:

```sh
python3 evaluation/export_results.py all --solver build/rcrst
python3 evaluation/run_ablation.py --solver-source src/rcrst.cpp
python3 evaluation/render_tables.py
```

The export includes:

- all four portfolios on the 28 quality cases, including parent arrays,
  independently measured `(L,R)`, per-method relations, contribution points,
  and one consistent hypervolume definition;
- complete outputs, validity, mode-coverage relations, and every wall time on
  50 held-out cases;
- every scaling instance and repeat through `n=2048`, with time, portfolio
  size, frontier, and per-process peak RSS where supported;
- reconstructed factor-two certificates and dominator status;
- exact small-instance oracle frontiers and gaps;
- a compact compile-time component ablation;
- UTC, OS/CPU, compiler, flags, thread settings, timeout, warm-up, and timing
  boundaries.

There is no encryption, signature, or checksum requirement. Cloning and
running the commands above is sufficient.

## Baseline boundary

`evaluation/baseline_portfolios.json` is the independently validated
nondominated union of:

- classic terminal-only Star/RMST/PD/BRBC/KRY;
- PD-II from the official 2018 PD-Rev source;
- the official 2023 MSPD/MSS implementation, exported before Steinerization.

The two recent source trees are included under `baselines/` with their original
BSD-3-Clause licenses and pinned revisions. Legacy inputs are translated by a
common offset when needed; this preserves every Manhattan distance. The frozen
baseline artifact has no comparable same-machine timing data, so this project
does not claim a runtime ratio against PD-II or MSPD/MSS.

`evaluation/internal_predecessor_union.json` additionally includes the
Environment-04 incumbent developed within this project. It is retained as a
separate internal stress test and is not part of the published-method
reference union or the main experimental comparison.

On the 28 development cases, both `balanced` and `quality` dominate the
published-method union on 23 cases and tie it on five. Against the individual
recent methods, each dominates PD-II on 25 cases (three ties) and the
terminal-export MSPD/MSS frontier on 23 cases (five ties). Full per-mode
relations and the normalized hypervolume definition are recorded in
`docs/EVALUATION.md`.

## Formalization boundary

`formal/` is a source snapshot containing only the completed, `sorry`-free
Lean modules for the core model/lower bounds, Manhattan parity, and the gcd
length lattice. It is not part of the C++ build, test, or experiment
reproduction contract.

The height-partition approximation theorem, lower-bound construction, and
NP-completeness reduction are not included because their formal proofs remain
unfinished. The main results are therefore not claimed as formally verified.

## Repository map

```text
src/          C++20 solver
tests/        25 production/property/certificate tests
benchmarks/   quality, held-out, and scaling JSONL datasets
evaluation/   independent checker and reproducible exporters
baselines/    redistributable author sources, licenses, and provenance
formal/       completed sorry-free Lean development
prompts/      frozen task specifications for conditions 01 through 05
docs/         algorithm, engineering, evaluation, and audit notes
results/      frozen raw outputs and tables generated only from raw data
```

## License

HP-RCRST is released under the MIT License. Third-party baseline directories
retain their own BSD-3-Clause license notices.
