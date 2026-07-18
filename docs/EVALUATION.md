# Evaluation

All results in this repository are generated from the checked-in C++ solver
and independently remeasured with Python integers. The authoritative
paper-facing summary is generated from `results/raw/`:

```sh
python3 evaluation/render_tables.py
```

## 28-case comparison

Run the public gate:

```sh
python3 evaluation/compare_frontiers.py \
  --solver build/rcrst \
  --dataset benchmarks/quality_instances.jsonl \
  --mode quality
```

The frozen result bundle contains 28 cases and complete outputs for all four
modes. The main reference is the published-method union of classic
Star/RMST/PD/BRBC/KRY, PD-II, and terminal-export MSPD/MSS:

| Mode | Dominance | Tie | Mixed | Loss | Normalized HV delta (sum) |
|---|---:|---:|---:|---:|---:|
| certified | 0 | 1 | 1 | 26 | -0.7478 |
| fast | 12 | 6 | 9 | 1 | +0.0654 |
| balanced | 23 | 5 | 0 | 0 | +0.0863 |
| quality | 23 | 5 | 0 | 0 | **+0.0863** |

The two stronger empirical modes have the same direct relation counts:

| Reference | Dominance | Tie | Mixed | Loss |
|---|---:|---:|---:|---:|
| PD-II | 25 | 3 | 0 | 0 |
| terminal-export MSPD/MSS | 23 | 5 | 0 | 0 |

The displayed hypervolume values are rounded sums of 28 normalized per-case
deltas. Exact values, reference corners, and normalization metadata are stored
in `results/raw/comparison_28_summary.json` and
`results/raw/hypervolume_metadata.json`.

Environment-04 is an in-project predecessor, not a published baseline. Its
separate comparison is retained only in
`results/raw/internal_predecessor_comparison_28.jsonl` and
`results/raw/internal_predecessor_comparison_28_summary.json`.

## Held-out ordering

All four modes returned valid portfolios on all 50 held-out cases. For the
three empirical tiers:

| Transition | Dominance | Tie | Mixed | Loss |
|---|---:|---:|---:|---:|
| fast → balanced | 21 | 29 | 0 | 0 |
| balanced → quality | 9 | 41 | 0 | 0 |

The certified mode is theorem-first and is not claimed to form a frontier
hierarchy with the empirical modes.

## Scaling through n=2048

Every one of the 360 scaling invocations completed: 30 instances × four modes
× three retained repeats. At `n=2048`:

| Mode | Invocation median | Invocation max | Median trees | Peak RSS |
|---|---:|---:|---:|---:|
| certified | 27.141 ms | 32.516 ms | 5 | 2.484 MiB |
| fast | 140.822 ms | 182.834 ms | 8 | 3.656 MiB |
| balanced | 142.153 ms | 220.393 ms | 8 | 3.750 MiB |
| quality | 182.072 ms | 302.258 ms | 8 | 4.047 MiB |

These are single-thread end-to-end process measurements on the environment
recorded in `results/raw/environment.json`. Every invocation, rather than only
a median, is retained in `results/raw/scaling_n2048.jsonl`.

## Certificates and exact-small

Independent certificate reconstruction passed on all 78 quality and held-out
cases. The regular portfolio contained the original factor-two certificate in
66 cases and a Pareto dominator in 12. Each record includes
`M, Delta, H, L, R, L/M, R/Delta`, and `c_I`.

The exact-small bundle enumerates every labeled tree on three six-terminal
cases and one eight-terminal cutoff case.  It uses the one-to-one Prüfer
encoding: each labeled tree corresponds to a sequence of `n-2` terminal
indices, so enumerating all `n^(n-2)` sequences enumerates all trees.  Quality
mode matches every exact oracle frontier.

## Runtime claim boundary

The frozen published-method union contains no comparable same-machine timing
metadata. The repository therefore reports candidate timings only and makes
no PD-II/MSPD runtime-ratio claim.
