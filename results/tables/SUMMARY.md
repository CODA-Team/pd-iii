# Generated result summary

This file is generated exclusively from `results/raw/`.

## 28-case comparison

| Mode | Dominance | Tie | Mixed | Loss | HV delta (sum) | HV delta (mean) |
|---|---:|---:|---:|---:|---:|---:|
| provably-good | 0 | 1 | 0 | 27 | -0.603755165435 | -0.0215626844798 |
| fast | 0 | 11 | 5 | 12 | -0.0127479380084 | -0.000455283500299 |
| balanced | 13 | 15 | 0 | 0 | 0.00497675163924 | 0.000177741129973 |
| quality | 13 | 15 | 0 | 0 | 0.00500821072716 | 0.000178864668827 |

The sum and mean columns are different aggregations of the same per-case values and must not be compared without their labels.

## Held-out coverage

| Transition | Dominance | Tie | Mixed | Loss |
|---|---:|---:|---:|---:|
| balanced->quality | 9 | 41 | 0 | 0 |
| fast->balanced | 21 | 29 | 0 | 0 |
| provably-good->fast | 44 | 3 | 3 | 0 |

## Scaling at n=2048

| Mode | Invocation median (ms) | Invocation max (ms) | Median trees | Peak RSS (MiB) |
|---|---:|---:|---:|---:|
| provably-good | 27.141 | 32.516 | 5.0 | 2.484 |
| fast | 140.822 | 182.834 | 8.0 | 3.656 |
| balanced | 142.153 | 220.393 | 8.0 | 3.750 |
| quality | 182.072 | 302.258 | 8.0 | 4.047 |

## Validation bundle

- Certificates: 78 cases, 0 failures; 66 original certificates and 12 Pareto dominators.
- Exact-small: 4 cases; quality exactly matches the oracle: `true`.
- Compact ablation: 6 variants, 0 failures.
