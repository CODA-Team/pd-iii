#!/usr/bin/env python3
"""Run and record the public C++ release checks (Lean is intentionally excluded)."""

from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import pathlib
import subprocess
import time


ROOT = pathlib.Path(__file__).resolve().parents[1]


def run(command: list[str], timeout: float) -> dict:
    environment = dict(os.environ)
    environment.update(
        {
            "PYTHONDONTWRITEBYTECODE": "1",
            "PYTHONHASHSEED": "0",
            "LANG": "C",
            "LC_ALL": "C",
            "OMP_NUM_THREADS": "1",
        }
    )
    started = time.perf_counter_ns()
    completed = subprocess.run(
        command,
        cwd=ROOT,
        text=True,
        capture_output=True,
        timeout=timeout,
        env=environment,
    )
    return {
        "command": command,
        "cwd": str(ROOT),
        "exit_code": completed.returncode,
        "wall_time_ms": (time.perf_counter_ns() - started) / 1_000_000,
        "stdout": completed.stdout,
        "stderr": completed.stderr,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--timeout", type=float, default=300.0)
    args = parser.parse_args()
    checks = [
        run(["make", "clean", "all", "test"], args.timeout),
        run(
            [
                "python3",
                "evaluation/compare_frontiers.py",
                "--solver",
                "build/rcrst",
                "--dataset",
                "benchmarks/quality_instances.jsonl",
                "--mode",
                "quality",
                "--timeout",
                "120",
            ],
            args.timeout,
        ),
        run(["make", "-C", "baselines", "clean", "all"], args.timeout),
    ]
    payload = {
        "captured_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "scope": (
            "C++ solver tests, public quality gate, and redistributable "
            "baseline builds; Lean snapshot intentionally excluded"
        ),
        "checks": checks,
        "passed": all(check["exit_code"] == 0 for check in checks),
    }
    output = ROOT / "results" / "raw" / "verification.json"
    output.write_text(
        json.dumps(payload, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )
    return 0 if payload["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
