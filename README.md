# PD-III

PD-III is a deterministic C++20 portfolio solver for the terminal-only
rectilinear cost–radius spanning-tree problem (RCRST). It is packaged so the
solver, tests, public benchmark, checker, recent baselines, completed Lean
files, and paper-facing raw data can be reproduced from one repository.

## Problem

The input is a set of distinct integer-coordinate terminals
`v[0], …, v[n-1]`; terminal `0` is the root. An output is a rooted spanning
tree over those terminals only. With Manhattan edge length, PD-III reports a
Pareto portfolio for:

- `L`: total tree length;
- `R`: maximum tree-path distance from root `0` to any terminal.

Steiner vertices are not allowed, and overlapping geometric realizations do
not share length.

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
| `provably-good` | Polynomial-time certified portfolio using a dense Prim MST, the star, and MST height partitions |
| `fast` | Low-latency empirical portfolio |
| `balanced` | Stronger small-instance search with a practical time/quality balance |
| `quality` | Strongest empirical portfolio used by the public 28-case gate |

For distinct terminals whose coordinates fit signed 64-bit integers,
`provably-good` always returns a tree satisfying

```text
L <= 2 M
R <= 2 Delta
```

where `M` is the exact terminal MST length and `Delta` is the maximum direct
root distance. Edge, path, and tree totals use `__int128`; potentially wider
comparison products use `boost::multiprecision::cpp_int`. This certified mode
rejects wider coordinate tokens explicitly. The empirical modes accept them
through the documented arbitrary-precision star fallback.

Only `provably-good` carries the universal factor-two guarantee. Claims about
`fast`, `balanced`, and `quality` are empirical and apply only to the
benchmarks checked into this repository.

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
- the official 2023 MSPD/MSS implementation, exported before Steinerization;
- the preceding Environment-04 incumbent.

The two recent source trees are included under `baselines/` with their original
BSD-3-Clause licenses and pinned revisions. Legacy inputs are translated by a
common offset when needed; this preserves every Manhattan distance. The frozen
baseline artifact has no comparable same-machine timing data, so this project
does not claim a runtime ratio against PD-II or MSPD/MSS.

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
prompts/      frozen 01, 02-v2, 03-v2, 04, and 05-v2 task contexts
docs/         algorithm, engineering, evaluation, and audit notes
results/      frozen raw outputs and tables generated only from raw data
```

## License

PD-III is released under the MIT License. Third-party baseline directories
retain their own BSD-3-Clause license notices.
