# Compact ablation

`evaluation/run_ablation.py` compiles six variants from the same
`src/rcrst.cpp`, runs every variant on all 28 quality cases, validates every
tree, and stores every command, output, time, and peak RSS in
`results/raw/ablation_compact.jsonl`.

```sh
python3 evaluation/run_ablation.py --solver-source src/rcrst.cpp
```

| Variant | Compile-time change | Dominance | Tie | Mixed | Loss | HV delta (sum) |
|---|---|---:|---:|---:|---:|---:|
| production | none | 13 | 15 | 0 | 0 | **0.00500821072716** |
| construction-only | remove heuristic search | 0 | 6 | 1 | 21 | -0.128689657284 |
| fixed-light | remove intensive small-case tier | 0 | 13 | 5 | 10 | -0.0117202299992 |
| no-deep-search | remove deep search stage | 9 | 16 | 2 | 1 | 0.00204823103982 |
| no-component-exchange | remove component reroot exchange | 8 | 16 | 4 | 0 | 0.00432531273949 |
| reduced-starts | reduce basin trials and seed caps | 12 | 15 | 1 | 0 | 0.00497058667572 |

The production variant is the only row that simultaneously has no mixed/loss
cases and achieves the strongest aggregate gain. Times are retained per case,
not copied from this table; the current host was under variable load during
the ablation, so only same-run rows should be compared.

The complete compiler command and macro list for every variant are stored in
`results/raw/ablation_compile_log.json`.
