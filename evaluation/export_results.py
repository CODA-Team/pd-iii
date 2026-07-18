#!/usr/bin/env python3
"""Export complete, independently validated HP-RCRST experiment records.

The exporter intentionally uses only the Python standard library.  It records
the command, input, exit status, stdout, stderr, wall time, independently
remeasured frontier, and (on Unix hosts with wait4) per-process peak RSS.
"""

from __future__ import annotations

import argparse
import datetime as dt
import decimal
import heapq
import itertools
import json
import math
import os
import pathlib
import platform
import signal
import subprocess
import sys
import tempfile
import time
from collections import Counter


ROOT = pathlib.Path(__file__).resolve().parents[1]
MODES = ("provably-good", "fast", "balanced", "quality")
QUALITY = ROOT / "benchmarks" / "quality_instances.jsonl"
HELDOUT = ROOT / "benchmarks" / "heldout_instances.jsonl"
SCALING = ROOT / "benchmarks" / "scaling_instances.jsonl"
REFERENCE = ROOT / "evaluation" / "baseline_portfolios.json"
PDII_REFERENCE = ROOT / "evaluation" / "pdii_portfolios.json"
MSS_REFERENCE = ROOT / "evaluation" / "mspd_mss_portfolios.json"
RAW = ROOT / "results" / "raw"


class ExportError(RuntimeError):
    pass


def json_line(value: object) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"))


def load_jsonl(path: pathlib.Path) -> list[dict]:
    records = []
    seen = set()
    for line_number, line in enumerate(
        path.read_text(encoding="utf-8").splitlines(), 1
    ):
        if not line.strip():
            continue
        try:
            item = json.loads(line)
        except json.JSONDecodeError as error:
            raise ExportError(f"{path}:{line_number}: {error}") from error
        case_id = item.get("id")
        points = item.get("terminals")
        if not isinstance(case_id, str) or not case_id or case_id in seen:
            raise ExportError(f"{path}:{line_number}: invalid/duplicate id")
        if not isinstance(points, list) or not points:
            raise ExportError(f"{path}:{line_number}: terminals required")
        tuples = []
        for point in points:
            if (
                not isinstance(point, list)
                or len(point) != 2
                or any(
                    isinstance(value, bool) or not isinstance(value, int)
                    for value in point
                )
            ):
                raise ExportError(f"{path}:{line_number}: invalid terminal")
            tuples.append(tuple(point))
        if len(tuples) != len(set(tuples)):
            raise ExportError(f"{path}:{line_number}: duplicate terminal")
        seen.add(case_id)
        records.append(item)
    return records


def manhattan(a: list[int], b: list[int]) -> int:
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


def measure(points: list[list[int]], parent: list[int]) -> tuple[int, int]:
    n = len(points)
    if not isinstance(parent, list) or len(parent) != n or parent[0] != -1:
        raise ExportError("invalid parent array/root")
    depth: list[int | None] = [None] * n
    depth[0] = 0
    total = 0
    for child in range(1, n):
        p = parent[child]
        if isinstance(p, bool) or not isinstance(p, int):
            raise ExportError("noninteger parent")
        if p < 0 or p >= n or p == child:
            raise ExportError(f"invalid parent {p} for vertex {child}")
        total += manhattan(points[child], points[p])
    for start in range(1, n):
        current = start
        chain = []
        visiting = set()
        while depth[current] is None:
            if current in visiting:
                raise ExportError("parent cycle")
            visiting.add(current)
            chain.append(current)
            current = parent[current]
            if current < 0 or current >= n:
                raise ExportError("parent chain misses root")
        value = depth[current]
        assert value is not None
        while chain:
            child = chain.pop()
            value += manhattan(points[child], points[parent[child]])
            depth[child] = value
    return total, max(value for value in depth if value is not None)


def frontier(metrics: list[tuple[int, int]]) -> list[tuple[int, int]]:
    result = []
    best_radius = None
    for length, radius in sorted(set(metrics)):
        if best_radius is None or radius < best_radius:
            result.append((length, radius))
            best_radius = radius
    return result


def covers(left: list[tuple[int, int]], right: list[tuple[int, int]]) -> bool:
    return all(
        any(a <= x and b <= y for a, b in left)
        for x, y in right
    )


def relation(
    candidate: list[tuple[int, int]], reference: list[tuple[int, int]]
) -> str:
    candidate_covers = covers(candidate, reference)
    reference_covers = covers(reference, candidate)
    if candidate_covers and not reference_covers:
        return "dominance"
    if candidate_covers and reference_covers:
        return "tie"
    if not candidate_covers and not reference_covers:
        return "mixed"
    return "loss"


def hypervolume(
    metrics: list[tuple[int, int]], corner: tuple[int, int]
) -> int:
    result = 0
    previous_radius = corner[1]
    for length, radius in frontier(metrics):
        if length >= corner[0] or radius >= previous_radius:
            continue
        result += (corner[0] - length) * (previous_radius - radius)
        previous_radius = radius
    return result


def rss_bytes(rusage: object | None) -> int | None:
    if rusage is None:
        return None
    value = int(getattr(rusage, "ru_maxrss"))
    return value if sys.platform == "darwin" else value * 1024


def execute(
    command: list[str],
    *,
    cwd: pathlib.Path,
    stdin: str,
    timeout: float,
) -> dict:
    """Run one process and collect per-child rusage without external tools."""

    environment = dict(os.environ)
    environment.update(
        {
            "PYTHONHASHSEED": "0",
            "LANG": "C",
            "LC_ALL": "C",
            "OMP_NUM_THREADS": "1",
            "OPENBLAS_NUM_THREADS": "1",
            "MKL_NUM_THREADS": "1",
            "VECLIB_MAXIMUM_THREADS": "1",
        }
    )
    started = time.perf_counter_ns()
    usage = None
    timed_out = False
    with tempfile.TemporaryDirectory(prefix="pdiii-run-") as directory:
        directory_path = pathlib.Path(directory)
        input_path = directory_path / "stdin"
        output_path = directory_path / "stdout"
        error_path = directory_path / "stderr"
        input_path.write_text(stdin, encoding="utf-8")
        with (
            input_path.open("r", encoding="utf-8") as input_stream,
            output_path.open("w", encoding="utf-8") as output_stream,
            error_path.open("w", encoding="utf-8") as error_stream,
        ):
            process = subprocess.Popen(
                command,
                cwd=cwd,
                stdin=input_stream,
                stdout=output_stream,
                stderr=error_stream,
                text=True,
                env=environment,
            )
            if hasattr(os, "wait4"):
                deadline = time.monotonic() + timeout
                while True:
                    pid, status, usage = os.wait4(process.pid, os.WNOHANG)
                    if pid:
                        process.returncode = os.waitstatus_to_exitcode(status)
                        break
                    if time.monotonic() >= deadline:
                        timed_out = True
                        process.send_signal(signal.SIGKILL)
                        _, status, usage = os.wait4(process.pid, 0)
                        process.returncode = os.waitstatus_to_exitcode(status)
                        break
                    time.sleep(0.001)
            else:
                try:
                    process.wait(timeout=timeout)
                except subprocess.TimeoutExpired:
                    timed_out = True
                    process.kill()
                    process.wait()
        elapsed_ms = (time.perf_counter_ns() - started) / 1_000_000
        stdout = output_path.read_text(encoding="utf-8")
        stderr = error_path.read_text(encoding="utf-8")
    return {
        "command": command,
        "cwd": str(cwd),
        "exit_code": process.returncode,
        "timed_out": timed_out,
        "wall_time_ms": elapsed_ms,
        "peak_rss_bytes": rss_bytes(usage),
        "stdout": stdout,
        "stderr": stderr,
    }


def invoke(
    solver: pathlib.Path,
    item: dict,
    mode: str,
    repeat: int,
    timeout: float,
    *,
    max_trees: int = 64,
) -> dict:
    payload_object = {
        "id": item["id"],
        "terminals": item["terminals"],
        "max_trees": max_trees,
    }
    payload = json_line(payload_object) + "\n"
    run = execute(
        [str(solver), "--mode", mode],
        cwd=solver.parent,
        stdin=payload,
        timeout=timeout,
    )
    record = {
        "case_id": item["id"],
        "n": len(item["terminals"]),
        "mode": mode,
        "repeat": repeat,
        "max_trees": max_trees,
        "input": payload_object,
        **run,
    }
    if run["timed_out"]:
        raise ExportError(
            f"{item['id']} {mode} repeat {repeat}: timeout after {timeout}s"
        )
    if run["exit_code"] != 0:
        raise ExportError(
            f"{item['id']} {mode} repeat {repeat}: exit "
            f"{run['exit_code']}: {run['stderr'][:400]}"
        )
    try:
        output = json.loads(run["stdout"])
    except json.JSONDecodeError as error:
        raise ExportError(
            f"{item['id']} {mode}: invalid stdout JSON: {error}"
        ) from error
    if not isinstance(output, dict) or not isinstance(output.get("trees"), list):
        raise ExportError(f"{item['id']} {mode}: missing trees")
    trees = output["trees"]
    if not 1 <= len(trees) <= max_trees:
        raise ExportError(f"{item['id']} {mode}: invalid portfolio size")
    parents = set()
    metrics = []
    tree_metrics = []
    for index, tree in enumerate(trees):
        if not isinstance(tree, dict):
            raise ExportError(f"{item['id']} {mode}: invalid tree {index}")
        parent = tree.get("parent")
        key = tuple(parent) if isinstance(parent, list) else None
        if key in parents:
            raise ExportError(f"{item['id']} {mode}: duplicate topology")
        parents.add(key)
        length, radius = measure(item["terminals"], parent)
        metrics.append((length, radius))
        tree_metrics.append(
            {
                "index": index,
                "tag": tree.get("tag"),
                "L": length,
                "R": radius,
            }
        )
    candidate = frontier(metrics)
    if len(candidate) != len(metrics):
        raise ExportError(f"{item['id']} {mode}: dominated/duplicate metric")
    record.update(
        {
            "valid": True,
            "portfolio_size": len(trees),
            "tree_metrics": tree_metrics,
            "frontier": [{"L": a, "R": b} for a, b in candidate],
        }
    )
    return record


def write_jsonl(path: pathlib.Path, records: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        "".join(json_line(record) + "\n" for record in records),
        encoding="utf-8",
    )


def write_json(path: pathlib.Path, value: object) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        json.dumps(value, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )


def record_frontier(record: dict) -> list[tuple[int, int]]:
    return [(item["L"], item["R"]) for item in record["frontier"]]


def load_reference(
    path: pathlib.Path, instances: list[dict]
) -> dict[str, list[dict]]:
    payload = json.loads(path.read_text(encoding="utf-8"))
    result = {}
    for item in instances:
        records = payload.get("cases", {}).get(item["id"])
        if not isinstance(records, list) or not records:
            raise ExportError(
                f"{item['id']}: missing reference portfolio in {path.name}"
            )
        for entry in records:
            observed = measure(item["terminals"], entry.get("parent"))
            if observed != (entry.get("L"), entry.get("R")):
                raise ExportError(
                    f"{item['id']}: metric mismatch in {path.name}"
                )
        result[item["id"]] = records
    return result


def reference_groups(records: list[dict]) -> dict[str, list[tuple[int, int]]]:
    groups: dict[str, list[tuple[int, int]]] = {}
    for entry in records:
        groups.setdefault(entry["method"], []).append((entry["L"], entry["R"]))
    groups["published-union"] = [
        (entry["L"], entry["R"]) for entry in records
    ]
    return {name: frontier(values) for name, values in groups.items()}


def export_comparison(
    solver: pathlib.Path, repeat_count: int, timeout: float
) -> None:
    instances = load_jsonl(QUALITY)
    references = load_reference(REFERENCE, instances)
    pdii_references = load_reference(PDII_REFERENCE, instances)
    mss_references = load_reference(MSS_REFERENCE, instances)
    records = []
    hv_cases: dict[str, dict] = {}
    relation_counts = {mode: Counter() for mode in MODES}
    relation_counts_by_reference = {
        mode: {
            "published-union": Counter(),
            "pdii-author-terminal": Counter(),
            "mspd-mss-2023-terminal": Counter(),
        }
        for mode in MODES
    }
    normalized_deltas = {mode: [] for mode in MODES}
    for item in instances:
        base_records = references[item["id"]]
        groups = reference_groups(base_records)
        groups["pdii-author-terminal"] = frontier(
            [(entry["L"], entry["R"]) for entry in pdii_references[item["id"]]]
        )
        groups["mspd-mss-2023-terminal"] = frontier(
            [(entry["L"], entry["R"]) for entry in mss_references[item["id"]]]
        )
        base_metrics = groups["published-union"]
        maximum_length = max(entry["L"] for entry in base_records)
        maximum_radius = max(entry["R"] for entry in base_records)
        corner = (
            maximum_length + max(1, maximum_length // 20),
            maximum_radius + max(1, maximum_radius // 20),
        )
        scale = max(1, corner[0] * corner[1])
        base_hv = hypervolume(base_metrics, corner)
        hv_case = {
            "case_id": item["id"],
            "corner": {"L": corner[0], "R": corner[1]},
            "corner_formula": "max(reference axis) + max(1, floor(max/20))",
            "normalization_denominator": scale,
            "reference_hypervolume": base_hv,
            "modes": {},
        }
        for mode in MODES:
            first_stdout = None
            for repeat in range(1, repeat_count + 1):
                record = invoke(solver, item, mode, repeat, timeout)
                candidate = record_frontier(record)
                if first_stdout is None:
                    first_stdout = record["stdout"]
                elif record["stdout"] != first_stdout:
                    raise ExportError(
                        f"{item['id']} {mode}: nondeterministic across repeats"
                    )
                relations = {
                    name: relation(candidate, group)
                    for name, group in groups.items()
                }
                record["reference_relations"] = relations
                record["reference_contribution_points"] = [
                    entry for entry in base_records
                ]
                record["candidate_contribution_points"] = record["tree_metrics"]
                records.append(record)
            outcome = relation(candidate, base_metrics)
            relation_counts[mode][outcome] += 1
            for name, counts in relation_counts_by_reference[mode].items():
                counts[relations[name]] += 1
            candidate_hv = hypervolume(candidate, corner)
            delta = (candidate_hv - base_hv) / scale
            normalized_deltas[mode].append(delta)
            hv_case["modes"][mode] = {
                "hypervolume": candidate_hv,
                "normalized_delta": delta,
                "relation": outcome,
            }
        hv_cases[item["id"]] = hv_case

    summary = {
        "dataset": str(QUALITY.relative_to(ROOT)),
        "reference": str(REFERENCE.relative_to(ROOT)),
        "direct_method_references": [
            str(PDII_REFERENCE.relative_to(ROOT)),
            str(MSS_REFERENCE.relative_to(ROOT)),
        ],
        "cases": len(instances),
        "repeats": repeat_count,
        "relation_counts": {
            mode: dict(counts) for mode, counts in relation_counts.items()
        },
        "relation_counts_by_reference": {
            mode: {
                name: dict(counts)
                for name, counts in references_for_mode.items()
            }
            for mode, references_for_mode in relation_counts_by_reference.items()
        },
        "normalized_hypervolume": {
            mode: {
                "sum_of_per_case_deltas": sum(values),
                "mean_of_per_case_deltas": sum(values) / len(values),
            }
            for mode, values in normalized_deltas.items()
        },
    }
    hypervolume_metadata = {
        "schema": "pd-iii-hypervolume-v1",
        "axes": ["L", "R"],
        "direction": "minimize",
        "frontier_filter": "sort unique (L,R); keep strictly decreasing R",
        "rectangle_rule": (
            "sweep increasing L from the case corner's R; accumulate "
            "(corner_L-L)*(previous_R-R)"
        ),
        "per_case_normalization": "hypervolume / (corner_L * corner_R)",
        "aggregation": {
            "sum": "sum of all normalized per-case deltas",
            "mean": "sum divided by the number of cases",
            "warning": (
                "Always label the aggregation. A sum and a mean differ by the "
                "case count and must not be compared as if they were the same score."
            ),
        },
        "cases": hv_cases,
    }
    write_jsonl(RAW / "comparison_28.jsonl", records)
    write_json(RAW / "comparison_28_summary.json", summary)
    write_json(RAW / "hypervolume_metadata.json", hypervolume_metadata)


def export_heldout(
    solver: pathlib.Path, repeat_count: int, timeout: float
) -> None:
    instances = load_jsonl(HELDOUT)
    records = []
    first: dict[tuple[str, str], dict] = {}
    for item in instances:
        for mode in MODES:
            first_stdout = None
            for repeat in range(1, repeat_count + 1):
                record = invoke(solver, item, mode, repeat, timeout)
                if first_stdout is None:
                    first_stdout = record["stdout"]
                    first[(item["id"], mode)] = record
                elif record["stdout"] != first_stdout:
                    raise ExportError(
                        f"{item['id']} {mode}: nondeterministic across repeats"
                    )
                records.append(record)
    transitions = (
        ("provably-good", "fast"),
        ("fast", "balanced"),
        ("balanced", "quality"),
    )
    counts = {f"{left}->{right}": Counter() for left, right in transitions}
    per_case = []
    for item in instances:
        item_relations = {}
        for left, right in transitions:
            outcome = relation(
                record_frontier(first[(item["id"], right)]),
                record_frontier(first[(item["id"], left)]),
            )
            item_relations[f"{left}->{right}"] = outcome
            counts[f"{left}->{right}"][outcome] += 1
        per_case.append({"case_id": item["id"], "relations": item_relations})
    write_jsonl(RAW / "heldout_50.jsonl", records)
    write_json(
        RAW / "heldout_50_summary.json",
        {
            "dataset": str(HELDOUT.relative_to(ROOT)),
            "cases": len(instances),
            "repeats": repeat_count,
            "transition_counts": {
                name: dict(values) for name, values in counts.items()
            },
            "per_case": per_case,
        },
    )


def export_scaling(
    solver: pathlib.Path, repeat_count: int, timeout: float
) -> None:
    instances = load_jsonl(SCALING)
    records = []
    deterministic: dict[tuple[str, str], str] = {}
    for item in instances:
        for mode in MODES:
            for repeat in range(1, repeat_count + 1):
                record = invoke(solver, item, mode, repeat, timeout)
                key = (item["id"], mode)
                if key in deterministic and deterministic[key] != record["stdout"]:
                    raise ExportError(
                        f"{item['id']} {mode}: nondeterministic across repeats"
                    )
                deterministic[key] = record["stdout"]
                records.append(record)
    write_jsonl(RAW / "scaling_n2048.jsonl", records)
    write_json(
        RAW / "scaling_n2048_summary.json",
        {
            "dataset": str(SCALING.relative_to(ROOT)),
            "cases": len(instances),
            "repeats": repeat_count,
            "modes": list(MODES),
            "invocations": len(records),
            "failures": 0,
            "peak_rss_available": all(
                record["peak_rss_bytes"] is not None for record in records
            ),
        },
    )


def canonical_prim(points: list[list[int]]) -> list[int]:
    n = len(points)
    if n == 1:
        return [-1]
    best: list[int | None] = [None] * n
    parent = [-1] * n
    used = [False] * n
    best[0] = 0
    for _ in range(n):
        available = [vertex for vertex in range(n) if not used[vertex]]
        vertex = min(
            available,
            key=lambda value: (
                best[value] is None,
                best[value] if best[value] is not None else 0,
                value,
            ),
        )
        used[vertex] = True
        for other in range(n):
            if used[other] or other == vertex:
                continue
            edge = manhattan(points[vertex], points[other])
            if best[other] is None or edge < best[other]:
                best[other] = edge
                parent[other] = vertex
    return parent


def factor_two_certificate(
    points: list[list[int]],
) -> tuple[list[int], int, int]:
    mst = canonical_prim(points)
    if len(points) == 1:
        return [-1], 0, 0
    mst_length = measure(points, mst)[0]
    delta = max(manhattan(points[0], point) for point in points)
    children = [[] for _ in points]
    for vertex in range(1, len(points)):
        children[mst[vertex]].append(vertex)
    order = []
    stack = [0]
    while stack:
        vertex = stack.pop()
        order.append(vertex)
        stack.extend(children[vertex])
    residual_height = [0] * len(points)
    parent = list(mst)
    for vertex in reversed(order):
        for child in children[vertex]:
            edge = manhattan(points[vertex], points[child])
            if edge + residual_height[child] <= delta:
                residual_height[vertex] = max(
                    residual_height[vertex],
                    edge + residual_height[child],
                )
            else:
                parent[child] = 0
    return parent, mst_length, delta


def rational(numerator: int, denominator: int) -> dict:
    if denominator == 0:
        return {"numerator": numerator, "denominator": 0, "decimal": None}
    context = decimal.Context(prec=18)
    value = context.divide(decimal.Decimal(numerator), decimal.Decimal(denominator))
    return {
        "numerator": numerator,
        "denominator": denominator,
        "decimal": format(value, "f"),
    }


def export_certificates(solver: pathlib.Path, timeout: float) -> None:
    datasets = (("quality", QUALITY), ("heldout", HELDOUT))
    output = []
    for dataset_name, path in datasets:
        for item in load_jsonl(path):
            certificate, mst_length, delta = factor_two_certificate(
                item["terminals"]
            )
            certificate_metric = measure(item["terminals"], certificate)
            exact = invoke(
                solver, item, "provably-good", 1, timeout, max_trees=1
            )
            portfolio = invoke(
                solver, item, "provably-good", 1, timeout, max_trees=64
            )
            exact_output = json.loads(exact["stdout"])["trees"][0]["parent"]
            if exact_output != certificate:
                raise ExportError(
                    f"{item['id']}: independent certificate mismatch"
                )
            candidates = record_frontier(portfolio)
            original = any(
                json.loads(portfolio["stdout"])["trees"][index]["parent"]
                == certificate
                for index in range(portfolio["portfolio_size"])
            )
            dominators = [
                {"L": length, "R": radius}
                for length, radius in candidates
                if length <= certificate_metric[0]
                and radius <= certificate_metric[1]
            ]
            if not original and not dominators:
                raise ExportError(f"{item['id']}: missing certificate dominator")
            length_ratio = rational(certificate_metric[0], mst_length)
            radius_ratio = rational(certificate_metric[1], delta)
            if (
                delta == 0
                or (
                    mst_length != 0
                    and certificate_metric[0] * delta
                    >= certificate_metric[1] * mst_length
                )
            ):
                c_i = length_ratio
            else:
                c_i = radius_ratio
            output.append(
                {
                    "dataset": dataset_name,
                    "case_id": item["id"],
                    "n": len(item["terminals"]),
                    "M": mst_length,
                    "Delta": delta,
                    "H": delta,
                    "certificate": {
                        "parent": certificate,
                        "L": certificate_metric[0],
                        "R": certificate_metric[1],
                        "L_over_M": length_ratio,
                        "R_over_Delta": radius_ratio,
                        "c_I": c_i,
                    },
                    "returned_status": "original" if original else "dominator",
                    "dominators": dominators,
                    "max_trees_1_run": exact,
                    "max_trees_64_run": portfolio,
                }
            )
    write_jsonl(RAW / "certificates.jsonl", output)
    write_json(
        RAW / "certificates_summary.json",
        {
            "cases": len(output),
            "datasets": [name for name, _ in datasets],
            "original": sum(
                record["returned_status"] == "original" for record in output
            ),
            "dominator": sum(
                record["returned_status"] == "dominator" for record in output
            ),
            "failures": 0,
        },
    )


def prufer_parent(sequence: tuple[int, ...], n: int) -> list[int]:
    degree = [1] * n
    for vertex in sequence:
        degree[vertex] += 1
    leaves = [vertex for vertex in range(n) if degree[vertex] == 1]
    heapq.heapify(leaves)
    edges = []
    for vertex in sequence:
        leaf = heapq.heappop(leaves)
        edges.append((leaf, vertex))
        degree[leaf] -= 1
        degree[vertex] -= 1
        if degree[vertex] == 1:
            heapq.heappush(leaves, vertex)
    if n > 1:
        edges.append((heapq.heappop(leaves), heapq.heappop(leaves)))
    adjacency = [[] for _ in range(n)]
    for a, b in edges:
        adjacency[a].append(b)
        adjacency[b].append(a)
    parent = [-2] * n
    parent[0] = -1
    stack = [0]
    while stack:
        vertex = stack.pop()
        for neighbor in adjacency[vertex]:
            if parent[neighbor] == -2:
                parent[neighbor] = vertex
                stack.append(neighbor)
    return parent


def exact_oracle(points: list[list[int]]) -> list[dict]:
    representatives: dict[tuple[int, int], list[int]] = {}
    n = len(points)
    for sequence in itertools.product(range(n), repeat=max(0, n - 2)):
        parent = prufer_parent(sequence, n)
        metric = measure(points, parent)
        representatives.setdefault(metric, parent)
    exact = frontier(list(representatives))
    return [
        {"L": length, "R": radius, "parent": representatives[(length, radius)]}
        for length, radius in exact
    ]


def exact_instances() -> list[dict]:
    return [
        {
            "id": "exact_n6_a",
            "terminals": [[0, 0], [4, 1], [-3, 5], [7, -2], [-5, -4], [2, 8]],
        },
        {
            "id": "exact_n6_b",
            "terminals": [[-8, 3], [0, 0], [1, 9], [11, 1], [5, -7], [-4, -6]],
        },
        {
            "id": "exact_n6_c",
            "terminals": [[0, 0], [2, 3], [6, 3], [9, -2], [-1, -5], [-7, 4]],
        },
        {
            "id": "exact_n8_cutoff",
            "terminals": [
                [0, 0],
                [7, 1],
                [-4, 8],
                [12, -3],
                [-9, -6],
                [3, 14],
                [16, 9],
                [-13, 5],
            ],
        },
    ]


def export_exact_small(solver: pathlib.Path, timeout: float) -> None:
    output = []
    for item in exact_instances():
        started = time.perf_counter_ns()
        oracle = exact_oracle(item["terminals"])
        oracle_ms = (time.perf_counter_ns() - started) / 1_000_000
        exact_frontier = [(entry["L"], entry["R"]) for entry in oracle]
        modes = {}
        for mode in MODES:
            run = invoke(solver, item, mode, 1, timeout)
            candidate = record_frontier(run)
            modes[mode] = {
                "relation_to_oracle": relation(candidate, exact_frontier),
                "missing_oracle_points": [
                    {"L": length, "R": radius}
                    for length, radius in exact_frontier
                    if not any(
                        a <= length and b <= radius for a, b in candidate
                    )
                ],
                "run": run,
            }
        output.append(
            {
                "case_id": item["id"],
                "terminals": item["terminals"],
                "n": len(item["terminals"]),
                "oracle_enumeration": "all labeled trees via Prüfer sequences",
                "labeled_trees_enumerated": len(item["terminals"])
                ** max(0, len(item["terminals"]) - 2),
                "oracle_wall_time_ms": oracle_ms,
                "oracle_frontier": oracle,
                "modes": modes,
            }
        )
    write_jsonl(RAW / "exact_small.jsonl", output)
    write_json(
        RAW / "exact_small_summary.json",
        {
            "cases": len(output),
            "all_quality_exact": all(
                item["modes"]["quality"]["relation_to_oracle"] == "tie"
                for item in output
            ),
            "failures": 0,
        },
    )


def command_output(command: list[str]) -> dict:
    completed = subprocess.run(
        command, text=True, capture_output=True, cwd=ROOT
    )
    return {
        "command": command,
        "exit_code": completed.returncode,
        "stdout": completed.stdout,
        "stderr": completed.stderr,
    }


def export_environment(
    solver: pathlib.Path,
    quality_repeat: int,
    heldout_repeat: int,
    scaling_repeat: int,
    timeout: float,
) -> None:
    git_commit = command_output(["git", "rev-parse", "HEAD"])
    git_status = command_output(["git", "status", "--short"])
    compiler = command_output(["c++", "--version"])
    metadata = {
        "captured_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "platform": {
            "system": platform.system(),
            "release": platform.release(),
            "version": platform.version(),
            "machine": platform.machine(),
            "processor": platform.processor(),
            "python": platform.python_version(),
        },
        "compiler": compiler,
        "build": {
            "source": "src/rcrst.cpp",
            "binary": str(solver.relative_to(ROOT)),
            "flags": "-O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic",
            "portable": True,
            "native_arch_flags": False,
        },
        "git": {
            "commit_command": git_commit,
            "status_command": git_status,
        },
        "thread_environment": {
            "OMP_NUM_THREADS": "1",
            "OPENBLAS_NUM_THREADS": "1",
            "MKL_NUM_THREADS": "1",
            "VECLIB_MAXIMUM_THREADS": "1",
            "PYTHONHASHSEED": "0",
            "LANG": "C",
            "LC_ALL": "C",
        },
        "timing_protocol": {
            "boundary": (
                "wall clock from immediately before process creation through "
                "process reap and output flush"
            ),
            "clock": "time.perf_counter_ns",
            "warm_up": "none; every invocation is retained",
            "quality_repeats": quality_repeat,
            "heldout_repeats": heldout_repeat,
            "scaling_repeats": scaling_repeat,
            "timeout_seconds_per_invocation": timeout,
            "peak_rss": (
                "per-child wait4 ru_maxrss; bytes on macOS, KiB converted to "
                "bytes on other Unix hosts"
            ),
        },
        "baseline_runtime": "not measured",
        "checksum_or_signature_gate": False,
    }
    write_json(RAW / "environment.json", metadata)


def arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "section",
        choices=(
            "all",
            "comparison",
            "heldout",
            "scaling",
            "certificates",
            "exact-small",
            "environment",
        ),
    )
    parser.add_argument(
        "--solver", type=pathlib.Path, default=ROOT / "build" / "rcrst"
    )
    parser.add_argument("--quality-repeat", type=int, default=1)
    parser.add_argument("--heldout-repeat", type=int, default=1)
    parser.add_argument("--scaling-repeat", type=int, default=3)
    parser.add_argument("--timeout", type=float, default=120.0)
    result = parser.parse_args()
    for name in ("quality_repeat", "heldout_repeat", "scaling_repeat"):
        if getattr(result, name) < 1:
            parser.error(f"--{name.replace('_', '-')} must be positive")
    if not math.isfinite(result.timeout) or result.timeout <= 0:
        parser.error("--timeout must be positive and finite")
    return result


def main() -> int:
    args = arguments()
    solver = args.solver.resolve()
    if not solver.is_file():
        raise ExportError(f"solver not found: {solver}")
    RAW.mkdir(parents=True, exist_ok=True)
    if args.section in ("all", "environment"):
        export_environment(
            solver,
            args.quality_repeat,
            args.heldout_repeat,
            args.scaling_repeat,
            args.timeout,
        )
    if args.section in ("all", "comparison"):
        export_comparison(solver, args.quality_repeat, args.timeout)
    if args.section in ("all", "heldout"):
        export_heldout(solver, args.heldout_repeat, args.timeout)
    if args.section in ("all", "scaling"):
        export_scaling(solver, args.scaling_repeat, args.timeout)
    if args.section in ("all", "certificates"):
        export_certificates(solver, args.timeout)
    if args.section in ("all", "exact-small"):
        export_exact_small(solver, args.timeout)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, ExportError) as error:
        print(f"export error: {error}", file=sys.stderr)
        raise SystemExit(1)
