#!/usr/bin/env python3
"""Validate and profile fast/balanced/quality modes by size and family."""

import argparse
import json
import os
import statistics
import subprocess
import time
from collections import defaultdict
from pathlib import Path


def manhattan(a, b):
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


def measure(points, parent):
    n = len(points)
    if not isinstance(parent, list) or len(parent) != n or parent[0] != -1:
        raise ValueError("invalid parent array")
    depth = [None] * n
    depth[0] = 0
    total = 0
    for child in range(1, n):
        p = parent[child]
        if isinstance(p, bool) or not isinstance(p, int) or p < 0 or p >= n or p == child:
            raise ValueError("invalid parent")
        total += manhattan(points[child], points[p])
    for start in range(1, n):
        chain, seen, current = [], set(), start
        while depth[current] is None:
            if current in seen:
                raise ValueError("cycle")
            seen.add(current)
            chain.append(current)
            current = parent[current]
            if current < 0 or current >= n:
                raise ValueError("disconnected")
        value = depth[current]
        while chain:
            child = chain.pop()
            value += manhattan(points[child], points[parent[child]])
            depth[child] = value
    return total, max(depth)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--solver", type=Path, required=True)
    parser.add_argument("--dataset", type=Path, required=True)
    parser.add_argument("--mode", action="append", choices=("fast", "balanced", "quality"))
    parser.add_argument("--repeat", type=int, default=3)
    parser.add_argument("--timeout", type=float, default=120.0)
    args = parser.parse_args()
    modes = args.mode or ["fast", "balanced", "quality"]
    instances = [json.loads(line) for line in args.dataset.open() if line.strip()]
    command = [str(args.solver.resolve())]
    if args.solver.suffix == ".py":
        command.insert(0, os.environ.get("PYTHON", "python3"))
    groups = defaultdict(list)
    for mode in modes:
        for item in instances:
            times = []
            frontier = None
            payload = json.dumps(
                {"id": item["id"], "terminals": item["terminals"], "max_trees": 64},
                separators=(",", ":"),
            ) + "\n"
            for _ in range(args.repeat):
                started = time.perf_counter()
                run = subprocess.run(
                    command + ["--mode", mode],
                    input=payload,
                    text=True,
                    capture_output=True,
                    timeout=args.timeout,
                    env={
                        "PATH": os.environ.get("PATH", ""),
                        "LANG": "C",
                        "LC_ALL": "C",
                        "OMP_NUM_THREADS": "1",
                    },
                )
                times.append((time.perf_counter() - started) * 1000.0)
                if run.returncode:
                    raise SystemExit(f"{item['id']} {mode}: exit {run.returncode}: {run.stderr[:300]}")
                output = json.loads(run.stdout)
                trees = output.get("trees")
                if not isinstance(trees, list) or not 1 <= len(trees) <= 64:
                    raise SystemExit(f"{item['id']} {mode}: invalid portfolio size")
                measured = sorted(set(measure(item["terminals"], tree["parent"]) for tree in trees))
                if frontier is not None and measured != frontier:
                    raise SystemExit(f"{item['id']} {mode}: nondeterministic output")
                frontier = measured
            n = len(item["terminals"])
            family = item["id"].split("_n", 1)[0].removeprefix("scale_")
            elapsed = statistics.median(times)
            groups[(mode, n)].append(elapsed)
            print(
                f"CASE id={item['id']} mode={mode} n={n} family={family} "
                f"trees={len(frontier)} median_ms={elapsed:.3f} max_ms={max(times):.3f}"
            )
    for (mode, n), values in sorted(groups.items()):
        print(
            f"SIZE mode={mode} n={n} cases={len(values)} "
            f"median_ms={statistics.median(values):.3f} max_ms={max(values):.3f}"
        )


if __name__ == "__main__":
    main()
