# Frozen results

`raw/` contains machine-readable, per-instance records produced directly by
the final executable. `tables/` is generated only from those raw records.
Human-facing summaries use the public name `certified`; the frozen raw mode
key and construction tags retain their legacy `provably-good` spelling.

Recreate the result bundle:

```sh
make
python3 evaluation/export_results.py all --solver build/rcrst
python3 evaluation/run_ablation.py --solver-source src/rcrst.cpp
python3 evaluation/render_tables.py
```

Every invocation record includes its command, input case, wall time, exit code,
stdout, and stderr. Scaling records also include per-process peak RSS when the
host exposes `wait4(2)` resource accounting. There is no signature, encryption,
or checksum gate: the repository builds and runs directly.

## Comparison boundary

`comparison_28.jsonl` and `comparison_28_summary.json` use only the published
reference union: classic terminal-only methods, PD-II, and terminal-export
MSPD/MSS. The frozen relations are:

| Mode | Dominance | Tie | Mixed | Loss | Normalized HV delta (sum) |
|---|---:|---:|---:|---:|---:|
| certified | 0 | 1 | 1 | 26 | -0.7478 |
| fast | 12 | 6 | 9 | 1 | +0.0654 |
| balanced | 23 | 5 | 0 | 0 | +0.0863 |
| quality | 23 | 5 | 0 | 0 | +0.0863 |

The `internal_predecessor_*` files add Environment-04 only for a separately
labeled in-project stress test. They are not the main baseline or the source
of the table above.

The result bundle contains candidate timings but no comparable same-machine
PD-II or MSPD/MSS timing. It therefore supports no candidate-to-baseline
runtime ratio.
