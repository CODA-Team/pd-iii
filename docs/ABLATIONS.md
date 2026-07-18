# Compact ablation

`evaluation/run_ablation.py` compiles six variants from the same
`src/rcrst.cpp`, runs every variant on all 28 quality cases, validates every
tree, and stores every command, output, time, and peak RSS in
`results/raw/ablation_compact.jsonl`.

```sh
python3 evaluation/run_ablation.py --solver-source src/rcrst.cpp
```

All relations and hypervolume deltas below use the published-method union:

| Variant | Compile-time change | Dominance | Tie | Mixed | Loss | HV delta (sum) |
|---|---|---:|---:|---:|---:|---:|
| production | none | 23 | 5 | 0 | 0 | **+0.0863** |
| construction-only | remove heuristic search | 1 | 9 | 8 | 10 | -0.0589 |
| scalable tier only | remove intensive small-case tier | 12 | 7 | 9 | 0 | +0.0665 |
| no-deep-search | remove deep search stage | 20 | 6 | 2 | 0 | +0.0840 |
| no-component-exchange | remove component reroot exchange | 23 | 5 | 0 | 0 | +0.0857 |
| reduced-starts | reduce search trials and seed caps | 23 | 5 | 0 | 0 | +0.0862 |

Production has the largest aggregate gain, but the nearly unchanged
`reduced-starts` result and the no-loss `no-component-exchange` result show
that the final portfolio is not explained by any single expensive operator.
Times are retained per case, not copied from this table; the current host was
under variable load during the ablation, so only same-run rows should be
compared.

The complete compiler command and macro list for every variant are stored in
`results/raw/ablation_compile_log.json`.
