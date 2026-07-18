# Evaluator baseline protocol

The private portfolio is the validated nondominated union documented in
`../baselines/BASELINES.md`: classic Star/RMST/PD/BRBC/KRY, author PD-II,
author 2023 MSPD/MSS terminal output, and the frozen Environment-04 incumbent.

The evaluator independently recomputes every baseline and candidate metric.
The quality-mode gate requires:

1. no Pareto regression on any case;
2. strict hypervolume gain on at least 25% of cases;
3. positive aggregate normalized hypervolume gain;
4. one to 64 valid terminal-only trees per case.

Passing prints `BEATS_RECENT_BASELINE_UNION`.
