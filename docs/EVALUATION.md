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
modes. Against the full classic + PD-II + MSPD/MSS + Environment-04 union:

| Mode | Dominance | Tie | Mixed | Loss | Normalized HV delta (sum) |
|---|---:|---:|---:|---:|---:|
| provably-good | 0 | 1 | 0 | 27 | -0.603755165435 |
| fast | 0 | 11 | 5 | 12 | -0.0127479380084 |
| balanced | 13 | 15 | 0 | 0 | 0.00497675163924 |
| quality | 13 | 15 | 0 | 0 | **0.00500821072716** |

The corresponding quality mean is `0.000178864668827`. The sum and mean are
different aggregations of the same 28 normalized per-case values; they must
always be labeled and must not be compared as if they were the same score.
The exact corner and normalization metadata for every case are stored in
`results/raw/hypervolume_metadata.json`.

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
| provably-good | 27.141 ms | 32.516 ms | 5 | 2.484 MiB |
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

The exact-small bundle enumerates every labeled tree via Prüfer sequences on
three six-terminal cases and one eight-terminal cutoff case. Quality mode
matches every exact oracle frontier.

## Runtime claim boundary

The frozen recent-baseline union contains no comparable same-machine timing
metadata. The repository therefore reports candidate timings only and makes
no PD-II/MSPD runtime-ratio claim.
