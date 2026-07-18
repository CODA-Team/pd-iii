# Evaluator reference protocol

The checked-in reference portfolio is the validated nondominated union
documented in `../baselines/BASELINES.md`: classic
Star/RMST/PD/BRBC/KRY, author PD-II, and author 2023 MSPD/MSS terminal output.
It contains published methods only.

The evaluator independently recomputes every baseline and candidate metric.
The quality-mode gate requires:

1. no Pareto regression on any case;
2. strict hypervolume gain on at least 25% of cases;
3. positive aggregate normalized hypervolume gain;
4. one to 64 valid terminal-only trees per case.

Passing prints `BEATS_PUBLISHED_BASELINE_UNION`.

`internal_predecessor_union.json` is never read by this gate. It is a separate
union that adds the in-project Environment-04 predecessor for an appendix
comparison.
