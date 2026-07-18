#!/usr/bin/env python3
"""Compare a candidate with the frozen union of published routing methods."""

import argparse
import json
import math
import os
import subprocess
import sys
import time
from pathlib import Path


HERE = Path(__file__).resolve().parent
BASELINES = HERE / "baseline_portfolios.json"


class EvalError(Exception):
    pass


def parse_args():
    parser = argparse.ArgumentParser()
    parser.add_argument("--solver", type=Path, required=True)
    parser.add_argument("--dataset", type=Path, required=True)
    parser.add_argument("--timeout", type=float, default=30.0)
    parser.add_argument("--mode", choices=("fast", "balanced", "quality"), default="quality")
    parser.add_argument("--case", action="append", dest="cases")
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("--timeout must be positive and finite")
    return args


def load_instances(path):
    result = []
    seen = set()
    with path.open(encoding="utf-8") as stream:
        for number, line in enumerate(stream, 1):
            if not line.strip():
                continue
            try:
                instance = json.loads(line)
            except json.JSONDecodeError as error:
                raise EvalError(f"dataset line {number}: {error}") from error
            case_id = instance.get("id")
            points = instance.get("terminals")
            if not isinstance(case_id, str) or not case_id or case_id in seen:
                raise EvalError(f"dataset line {number}: invalid/duplicate id")
            if not isinstance(points, list) or len(points) < 1:
                raise EvalError(f"dataset line {number}: terminals required")
            tuples = []
            for point in points:
                if (
                    not isinstance(point, list) or len(point) != 2
                    or isinstance(point[0], bool) or isinstance(point[1], bool)
                    or not isinstance(point[0], int) or not isinstance(point[1], int)
                ):
                    raise EvalError(f"dataset line {number}: invalid terminal")
                tuples.append(tuple(point))
            if len(set(tuples)) != len(tuples):
                raise EvalError(f"dataset line {number}: duplicate terminal")
            seen.add(case_id)
            result.append(instance)
    return result


def manhattan(left, right):
    return abs(left[0] - right[0]) + abs(left[1] - right[1])


def measure(points, parent):
    n = len(points)
    if not isinstance(parent, list) or len(parent) != n:
        raise EvalError(f"parent array must have length {n}")
    if any(isinstance(value, bool) or not isinstance(value, int) for value in parent):
        raise EvalError("parent entries must be integers")
    if parent[0] != -1:
        raise EvalError("parent[0] must be -1")
    total = 0
    distance = [None] * n
    distance[0] = 0
    for vertex in range(1, n):
        p = parent[vertex]
        if p < 0 or p >= n or p == vertex:
            raise EvalError(f"invalid parent for vertex {vertex}")
        total += manhattan(points[vertex], points[p])
    for vertex in range(1, n):
        current = vertex
        chain = []
        visiting = set()
        while distance[current] is None:
            if current in visiting:
                raise EvalError(f"parent cycle through vertex {current}")
            visiting.add(current)
            chain.append(current)
            current = parent[current]
            if current < 0 or current >= n:
                raise EvalError("parent chain does not reach root")
        value = distance[current]
        while chain:
            child = chain.pop()
            value += manhattan(points[child], points[parent[child]])
            distance[child] = value
    return total, max(distance)


def frontier(points):
    unique = sorted(set(points))
    result = []
    best_radius = None
    for length, radius in unique:
        if best_radius is None or radius < best_radius:
            result.append((length, radius))
            best_radius = radius
    return result


def dominates(left, right):
    return left[0] <= right[0] and left[1] <= right[1]


def hypervolume(points, reference):
    result = 0
    previous_radius = reference[1]
    for length, radius in frontier(points):
        if length >= reference[0] or radius >= previous_radius:
            continue
        result += (reference[0] - length) * (previous_radius - radius)
        previous_radius = radius
    return result


def command_for(path, mode):
    resolved = path.resolve()
    if not resolved.is_file():
        raise EvalError(f"solver not found: {path}")
    command = [sys.executable, str(resolved)] if resolved.suffix == ".py" else [str(resolved)]
    return command + ["--mode", mode]


def run_solver(command, cwd, instance, timeout):
    environment = {
        "PATH": os.environ.get("PATH", ""),
        "PYTHONHASHSEED": "0",
        "LANG": "C",
        "LC_ALL": "C",
        "OMP_NUM_THREADS": "1",
    }
    payload = {"id": instance["id"], "terminals": instance["terminals"], "max_trees": 64}
    started = time.perf_counter()
    try:
        run = subprocess.run(
            command, cwd=cwd, input=json.dumps(payload, separators=(",", ":")) + "\n",
            text=True, capture_output=True, timeout=timeout, env=environment,
        )
    except subprocess.TimeoutExpired as error:
        raise EvalError(f"timeout after {timeout:g}s") from error
    elapsed = (time.perf_counter() - started) * 1000.0
    if run.returncode != 0:
        raise EvalError(f"solver exit {run.returncode}: {run.stderr.strip()[:400]}")
    try:
        output = json.loads(run.stdout)
    except json.JSONDecodeError as error:
        raise EvalError(f"stdout is not exactly one JSON object: {error}") from error
    if not isinstance(output, dict) or not isinstance(output.get("trees"), list):
        raise EvalError("output must contain a trees list")
    if not output["trees"] or len(output["trees"]) > 64:
        raise EvalError("trees list must contain 1..64 entries")
    return output["trees"], elapsed


def candidate_metrics(points, trees):
    metrics = []
    parents = set()
    for index, tree in enumerate(trees):
        if not isinstance(tree, dict):
            raise EvalError(f"tree {index} is not an object")
        parent = tree.get("parent")
        key = tuple(parent) if isinstance(parent, list) else None
        if key in parents:
            continue
        parents.add(key)
        metrics.append(measure(points, parent))
    if not metrics:
        raise EvalError("portfolio has no distinct valid trees")
    return metrics


def main():
    args = parse_args()
    try:
        instances = load_instances(args.dataset.resolve())
        reference_portfolios = json.loads(BASELINES.read_text(encoding="utf-8"))
        command = command_for(args.solver, args.mode)
        solver_dir = args.solver.resolve().parent
        if args.cases:
            wanted = set(args.cases)
            instances = [item for item in instances if item["id"] in wanted]
            missing = wanted - {item["id"] for item in instances}
            if missing:
                raise EvalError("unknown case(s): " + ", ".join(sorted(missing)))
    except (OSError, ValueError, EvalError) as error:
        print(f"evaluator error: {error}", file=sys.stderr)
        return 2

    regressions = 0
    strict_cases = 0
    total_baseline_normalized = 0.0
    total_candidate_normalized = 0.0
    failures = 0
    total_ms = 0.0
    for instance in instances:
        case_id = instance["id"]
        try:
            records = reference_portfolios["cases"][case_id]
            baseline_metrics = []
            for record in records:
                measured = measure(instance["terminals"], record["parent"])
                if measured != (record["L"], record["R"]):
                    raise EvalError("published baseline metric mismatch")
                baseline_metrics.append(measured)
            baseline_frontier = frontier(baseline_metrics)
            trees, elapsed = run_solver(command, solver_dir, instance, args.timeout)
            total_ms += elapsed
            candidate = frontier(candidate_metrics(instance["terminals"], trees))
            regressed = any(not any(dominates(point, base) for point in candidate) for base in baseline_frontier)
            max_length = max(length for length, _ in baseline_metrics)
            max_radius = max(radius for _, radius in baseline_metrics)
            reference = (max_length + max(1, max_length // 20), max_radius + max(1, max_radius // 20))
            baseline_hv = hypervolume(baseline_frontier, reference)
            candidate_hv = hypervolume(candidate, reference)
            scale = max(1, reference[0] * reference[1])
            total_baseline_normalized += baseline_hv / scale
            total_candidate_normalized += candidate_hv / scale
            strict = candidate_hv > baseline_hv
            regressions += int(regressed)
            strict_cases += int(strict and not regressed)
            print(
                f"CASE {case_id} baseline_frontier={len(baseline_frontier)} "
                f"candidate_frontier={len(candidate)} nonregression={not regressed} "
                f"hv_gain={candidate_hv - baseline_hv} time_ms={elapsed:.3f}"
            )
        except (OSError, ValueError, KeyError, EvalError) as error:
            failures += 1
            print(f"FAIL {case_id}: {error}")

    required_strict = math.ceil(len(instances) * 0.25)
    aggregate_gain = total_candidate_normalized - total_baseline_normalized
    passed = failures == 0 and regressions == 0 and strict_cases >= required_strict and aggregate_gain > 1e-15
    print(
        f"SUMMARY cases={len(instances)} failures={failures} regressions={regressions} "
        f"strict_cases={strict_cases}/{required_strict} normalized_hv_gain={aggregate_gain:.12g} "
        f"solver_ms={total_ms:.3f}"
    )
    print(
        "BEATS_PUBLISHED_BASELINE_UNION"
        if passed
        else "DOES_NOT_YET_BEAT_PUBLISHED_BASELINE_UNION"
    )
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
