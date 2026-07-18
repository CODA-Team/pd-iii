# Generated result summary

This file is generated exclusively from `results/raw/`.

## 28-case comparison

| Mode | Dominance | Tie | Mixed | Loss | HV delta (sum) | HV delta (mean) |
|---|---:|---:|---:|---:|---:|---:|
| certified | 0 | 1 | 1 | 26 | -0.7478 | -0.0267 |
| fast | 12 | 6 | 9 | 1 | 0.0654 | 0.0023 |
| balanced | 23 | 5 | 0 | 0 | 0.0863 | 0.0031 |
| quality | 23 | 5 | 0 | 0 | 0.0863 | 0.0031 |

The sum and mean columns are different aggregations of the same per-case values and must not be compared without their labels.

## Direct published-method coverage

| Mode | Reference | Dominance | Tie | Mixed | Loss |
|---|---|---:|---:|---:|---:|
| certified | MSPD/MSS | 0 | 1 | 2 | 25 |
| certified | PD-II | 0 | 1 | 10 | 17 |
| certified | Published union | 0 | 1 | 1 | 26 |
| fast | MSPD/MSS | 17 | 6 | 4 | 1 |
| fast | PD-II | 17 | 4 | 7 | 0 |
| fast | Published union | 12 | 6 | 9 | 1 |
| balanced | MSPD/MSS | 23 | 5 | 0 | 0 |
| balanced | PD-II | 25 | 3 | 0 | 0 |
| balanced | Published union | 23 | 5 | 0 | 0 |
| quality | MSPD/MSS | 23 | 5 | 0 | 0 |
| quality | PD-II | 25 | 3 | 0 | 0 |
| quality | Published union | 23 | 5 | 0 | 0 |

## Held-out coverage

| Transition | Dominance | Tie | Mixed | Loss |
|---|---:|---:|---:|---:|
| balanced->quality | 9 | 41 | 0 | 0 |
| fast->balanced | 21 | 29 | 0 | 0 |
| certified->fast | 44 | 3 | 3 | 0 |

## Scaling at n=2048

| Mode | Invocation median (ms) | Invocation max (ms) | Median trees | Peak RSS (MiB) |
|---|---:|---:|---:|---:|
| certified | 27.141 | 32.516 | 5.0 | 2.484 |
| fast | 140.822 | 182.834 | 8.0 | 3.656 |
| balanced | 142.153 | 220.393 | 8.0 | 3.750 |
| quality | 182.072 | 302.258 | 8.0 | 4.047 |

## Validation bundle

- Certificates: 78 cases, 0 failures; 66 original certificates and 12 Pareto dominators.
- Exact-small: 4 cases; quality exactly matches the oracle: `true`.
- Compact ablation: 6 variants, 0 failures.
