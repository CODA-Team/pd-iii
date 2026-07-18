#!/usr/bin/env python3
"""Build and freeze a compact, per-case HP-RCRST component ablation."""

from __future__ import annotations

import argparse
import json
import math
import pathlib
import statistics
import subprocess
import sys

from export_results import (
    QUALITY,
    RAW,
    REFERENCE,
    ROOT,
    ExportError,
    frontier,
    hypervolume,
    invoke,
    json_line,
    load_jsonl,
    measure,
    relation,
    write_json,
    write_jsonl,
)


VARIANTS = {
    "production": [],
    "construction-only": ["-DRCRST_ABLATE_ALL_SEARCH"],
    "fixed-light": ["-DRCRST_QUALITY_EXHAUSTIVE_N=0"],
    "no-deep-search": ["-DRCRST_ABLATE_DEEP_SEARCH"],
    "no-component-exchange": ["-DRCRST_ABLATE_COMPONENT_EXCHANGE"],
    "reduced-starts": [
        "-DRCRST_QUALITY_BASIN_TRIALS=16",
        "-DRCRST_COMPANION_BASIN_TRIALS=16",
        "-DRCRST_COMPANION_CLUSTERED_BASIN_TRIALS=16",
        "-DRCRST_QUALITY_SEED_LIMIT=16",
        "-DRCRST_COMPANION_SEED_LIMIT=12",
    ],
}


def compile_variant(
    compiler: str,
    source: pathlib.Path,
    output: pathlib.Path,
    definitions: list[str],
) -> dict:
    output.parent.mkdir(parents=True, exist_ok=True)
    command = [
        compiler,
        "-O3",
        "-DNDEBUG",
        "-std=c++20",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        *definitions,
        str(source),
        "-o",
        str(output),
    ]
    completed = subprocess.run(
        command,
        cwd=ROOT,
        text=True,
        capture_output=True,
    )
    record = {
        "variant": output.name,
        "command": command,
        "cwd": str(ROOT),
        "exit_code": completed.returncode,
        "stdout": completed.stdout,
        "stderr": completed.stderr,
        "definitions": definitions,
    }
    if completed.returncode:
        raise ExportError(
            f"compile {output.name} failed: {completed.stderr[-1000:]}"
        )
    return record


def arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--solver-source",
        type=pathlib.Path,
        default=ROOT / "src" / "rcrst.cpp",
    )
    parser.add_argument("--compiler", default="c++")
    parser.add_argument("--timeout", type=float, default=120.0)
    result = parser.parse_args()
    if not math.isfinite(result.timeout) or result.timeout <= 0:
        parser.error("--timeout must be positive and finite")
    return result


def main() -> int:
    args = arguments()
    source = args.solver_source.resolve()
    if not source.is_file():
        raise ExportError(f"source not found: {source}")
    instances = load_jsonl(QUALITY)
    reference_payload = json.loads(REFERENCE.read_text(encoding="utf-8"))
    build_dir = ROOT / "build" / "ablation"
    compile_records = []
    raw_records = []
    summaries = {}
    for variant, definitions in VARIANTS.items():
        binary = build_dir / variant
        compile_records.append(
            compile_variant(args.compiler, source, binary, definitions)
        )
        counts = {name: 0 for name in ("dominance", "tie", "mixed", "loss")}
        normalized = []
        times = []
        for item in instances:
            base_records = reference_payload["cases"][item["id"]]
            baseline_metrics = []
            for entry in base_records:
                observed = measure(item["terminals"], entry["parent"])
                if observed != (entry["L"], entry["R"]):
                    raise ExportError(
                        f"{item['id']}: baseline metric mismatch"
                    )
                baseline_metrics.append(observed)
            baseline = frontier(baseline_metrics)
            run = invoke(binary, item, "quality", 1, args.timeout)
            candidate = [
                (entry["L"], entry["R"]) for entry in run["frontier"]
            ]
            outcome = relation(candidate, baseline)
            counts[outcome] += 1
            max_length = max(length for length, _ in baseline_metrics)
            max_radius = max(radius for _, radius in baseline_metrics)
            corner = (
                max_length + max(1, max_length // 20),
                max_radius + max(1, max_radius // 20),
            )
            scale = max(1, corner[0] * corner[1])
            base_hv = hypervolume(baseline, corner)
            candidate_hv = hypervolume(candidate, corner)
            delta = (candidate_hv - base_hv) / scale
            times.append(run["wall_time_ms"])
            run.update(
                {
                    "variant": variant,
                    "definitions": definitions,
                    "relation_to_reference": outcome,
                    "hypervolume": {
                        "corner": {"L": corner[0], "R": corner[1]},
                        "reference": base_hv,
                        "candidate": candidate_hv,
                        "normalization_denominator": scale,
                        "normalized_delta": delta,
                    },
                }
            )
            raw_records.append(run)
            normalized.append(delta)
        summaries[variant] = {
            "definitions": definitions,
            "cases": len(instances),
            "relation_counts": counts,
            "normalized_hypervolume_delta_sum": sum(normalized),
            "normalized_hypervolume_delta_mean": (
                sum(normalized) / len(normalized)
            ),
            "solver_wall_time_ms_sum": sum(times),
            "case_wall_time_ms_median": statistics.median(times),
            "case_wall_time_ms_max": max(times),
        }
    write_jsonl(RAW / "ablation_compact.jsonl", raw_records)
    write_json(RAW / "ablation_compile_log.json", compile_records)
    write_json(
        RAW / "ablation_compact_summary.json",
        {
            "dataset": str(QUALITY.relative_to(ROOT)),
            "compiler": args.compiler,
            "flags": [
                "-O3",
                "-DNDEBUG",
                "-std=c++20",
                "-Wall",
                "-Wextra",
                "-Wpedantic",
            ],
            "variants": summaries,
            "failures": 0,
        },
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, ExportError) as error:
        print(f"ablation error: {error}", file=sys.stderr)
        raise SystemExit(1)
