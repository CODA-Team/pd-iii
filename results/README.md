# Frozen results

`raw/` contains machine-readable, per-instance records produced directly by
the final executable. `tables/` is generated only from those raw records.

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
