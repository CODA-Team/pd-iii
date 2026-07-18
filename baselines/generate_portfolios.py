#!/usr/bin/env python3
"""Generate a validated terminal-only RCRST baseline union.

The script orchestrates pinned author binaries; it does not reimplement PD-II
or MSPD.  All emitted trees are independently validated and remeasured.
"""

from __future__ import annotations

import argparse
import json
import math
import os
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class BaselineError(RuntimeError):
    pass


def arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--dataset", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--classic", type=Path)
    parser.add_argument("--incumbent", type=Path)
    parser.add_argument(
        "--pdrev",
        type=Path,
        default=ROOT / "baselines/bin/pd_rev_author_st",
    )
    parser.add_argument(
        "--mss",
        type=Path,
        default=ROOT / "baselines/bin/mspd_mss_terminal_author_st",
    )
    parser.add_argument("--skip-pdii", action="store_true")
    parser.add_argument("--skip-mss", action="store_true")
    parser.add_argument("--timeout", type=float, default=180.0)
    return parser.parse_args()


def load_instances(path: Path) -> list[dict]:
    result = []
    seen = set()
    with path.open(encoding="utf-8") as stream:
        for number, line in enumerate(stream, 1):
            if not line.strip():
                continue
            item = json.loads(line)
            case_id = item.get("id")
            points = item.get("terminals")
            if not isinstance(case_id, str) or not case_id or case_id in seen:
                raise BaselineError(f"invalid/duplicate id at line {number}")
            if not isinstance(points, list) or not points:
                raise BaselineError(f"missing terminals at line {number}")
            tuples = []
            for point in points:
                if (
                    not isinstance(point, list)
                    or len(point) != 2
                    or isinstance(point[0], bool)
                    or isinstance(point[1], bool)
                    or not isinstance(point[0], int)
                    or not isinstance(point[1], int)
                ):
                    raise BaselineError(f"invalid terminal at line {number}")
                tuples.append(tuple(point))
            if len(tuples) != len(set(tuples)):
                raise BaselineError(f"duplicate terminal at line {number}")
            seen.add(case_id)
            result.append({"id": case_id, "terminals": points})
    return result


def translated(points: list[list[int]]) -> list[list[int]]:
    min_x = min(point[0] for point in points)
    min_y = min(point[1] for point in points)
    result = [[point[0] - min_x, point[1] - min_y] for point in points]
    maximum = max(max(point) for point in result)
    if maximum >= 2**31:
        raise BaselineError(
            "author baseline uses 32-bit coordinates; span exceeds signed range"
        )
    return result


def write_author_input(path: Path, instances: list[dict]) -> None:
    with path.open("w", encoding="utf-8") as stream:
        for item in instances:
            points = translated(item["terminals"])
            stream.write(f"Net {item['id']} {len(points)}\n")
            for index, (x, y) in enumerate(points):
                stream.write(f"{index} {x} {y}\n")
            stream.write("\n")


def manhattan(left: list[int], right: list[int]) -> int:
    return abs(left[0] - right[0]) + abs(left[1] - right[1])


def measure(points: list[list[int]], parent: list[int]) -> tuple[int, int]:
    n = len(points)
    if not isinstance(parent, list) or len(parent) != n:
        raise BaselineError(f"parent length {len(parent)} does not match n={n}")
    if any(isinstance(value, bool) or not isinstance(value, int) for value in parent):
        raise BaselineError("noninteger parent")
    if parent[0] != -1:
        raise BaselineError("root parent must be -1")
    total = 0
    depth: list[int | None] = [None] * n
    depth[0] = 0
    for child in range(1, n):
        p = parent[child]
        if p < 0 or p >= n or p == child:
            raise BaselineError(f"invalid parent {p} for {child}")
        total += manhattan(points[child], points[p])
    for start in range(1, n):
        current = start
        chain = []
        visiting = set()
        while depth[current] is None:
            if current in visiting:
                raise BaselineError("parent cycle")
            visiting.add(current)
            chain.append(current)
            current = parent[current]
            if current < 0 or current >= n:
                raise BaselineError("chain does not reach root")
        value = depth[current]
        assert value is not None
        while chain:
            child = chain.pop()
            value += manhattan(points[child], points[parent[child]])
            depth[child] = value
    return total, max(value for value in depth if value is not None)


def record(method: str, points: list[list[int]], parent: list[int], **meta) -> dict:
    normalized = list(parent)
    normalized[0] = -1
    length, radius = measure(points, normalized)
    result = {"method": method, "L": length, "R": radius, "parent": normalized}
    result.update(meta)
    return result


def run(
    command: list[str], cwd: Path, timeout: float, accepted: tuple[int, ...] = (0, 1)
) -> subprocess.CompletedProcess[str]:
    environment = dict(os.environ)
    environment.update(
        {
            "OMP_NUM_THREADS": "1",
            "LANG": "C",
            "LC_ALL": "C",
        }
    )
    completed = subprocess.run(
        command,
        cwd=cwd,
        text=True,
        capture_output=True,
        timeout=timeout,
        env=environment,
    )
    if completed.returncode not in accepted:
        raise BaselineError(
            f"command failed ({completed.returncode}): {' '.join(command)}\n"
            f"{completed.stderr[-1000:]}"
        )
    return completed


def parse_pdii(path: Path, instances: list[dict], alpha: float) -> dict[str, list[dict]]:
    lines = path.read_text(encoding="utf-8").splitlines()
    cursor = 0
    result: dict[str, list[dict]] = {item["id"]: [] for item in instances}
    for item in instances:
        while cursor < len(lines) and not lines[cursor].strip():
            cursor += 1
        if cursor >= len(lines) or not lines[cursor].startswith("Net "):
            raise BaselineError("malformed PD_II.txt header")
        parts = lines[cursor].split()
        count = int(parts[-1])
        cursor += 1
        parent = [0] * count
        for _ in range(count):
            parts = lines[cursor].split()
            child, par = int(parts[0]), int(parts[3])
            parent[child] = par
            cursor += 1
        if count != len(item["terminals"]):
            raise BaselineError("PD-II changed terminal count")
        result[item["id"]].append(
            record(
                "pdii-author-terminal",
                item["terminals"],
                parent,
                alpha1=alpha,
                alpha2=alpha,
                flipping_distance=2,
            )
        )
    return result


def pdii_records(
    binary: Path, author_input: Path, instances: list[dict], timeout: float
) -> dict[str, list[dict]]:
    aggregate: dict[str, list[dict]] = {item["id"]: [] for item in instances}
    for step in range(1, 20):
        alpha = step / 20.0
        with tempfile.TemporaryDirectory(prefix="rcrst-pdii-") as directory:
            cwd = Path(directory)
            run(
                [
                    str(binary.resolve()),
                    "-f",
                    str(author_input.resolve()),
                    "-a1",
                    f"{alpha:.2f}",
                    "-bu",
                    "1",
                    "-a2",
                    f"{alpha:.2f}",
                    "-d",
                    "2",
                    "-hv",
                    "0",
                    "-v",
                    "1",
                ],
                cwd,
                timeout,
            )
            parsed = parse_pdii(cwd / "PD_II.txt", instances, alpha)
            for case_id, values in parsed.items():
                aggregate[case_id].extend(values)
    return aggregate


def mss_payload(path: Path) -> dict:
    payload = json.loads(path.read_text(encoding="utf-8"))
    try:
        return payload[0][0]
    except (IndexError, KeyError, TypeError) as error:
        raise BaselineError("unexpected MSPD/MSS output structure") from error


def mss_records(
    binary: Path, author_input: Path, instances: list[dict], timeout: float
) -> dict[str, list[dict]]:
    aggregate: dict[str, list[dict]] = {item["id"]: [] for item in instances}
    for kappa in (1, 2, 3, 4):
        for lam in (1, 2, 3, 4):
            with tempfile.TemporaryDirectory(prefix="rcrst-mss-") as directory:
                cwd = Path(directory)
                output = cwd / "mss.json"
                run(
                    [
                        str(binary.resolve()),
                        "-f",
                        str(author_input.resolve()),
                        "-out",
                        str(output),
                        "-lambda",
                        str(lam),
                        "-KNN",
                        str(kappa),
                    ],
                    cwd,
                    timeout,
                )
                payload = mss_payload(output)
                for index, item in enumerate(instances):
                    net = payload[f"net{index}"]
                    for family in (
                        "withoutSeeds",
                        "withOneSeed",
                        "withTwoSeeds",
                        "withThreeSeeds",
                    ):
                        for candidate in net[family]:
                            parent = candidate["parentIndicies"]
                            if len(parent) != len(item["terminals"]):
                                raise BaselineError("MSPD changed terminal count")
                            aggregate[item["id"]].append(
                                record(
                                    "mspd-mss-2023-terminal",
                                    item["terminals"],
                                    parent,
                                    alpha=candidate["alpha"],
                                    kappa=kappa,
                                    lambda_=lam,
                                    seeds=candidate.get("seededEdges", []),
                                )
                            )
    return aggregate


def incumbent_records(
    solver: Path, instances: list[dict], timeout: float
) -> dict[str, list[dict]]:
    aggregate: dict[str, list[dict]] = {item["id"]: [] for item in instances}
    command = [str(solver.resolve())]
    if solver.suffix == ".py":
        command = [os.environ.get("PYTHON", "python3"), str(solver.resolve())]
    for item in instances:
        payload = json.dumps(
            {"id": item["id"], "terminals": item["terminals"], "max_trees": 64},
            separators=(",", ":"),
        )
        completed = subprocess.run(
            command,
            cwd=solver.resolve().parent,
            input=payload + "\n",
            text=True,
            capture_output=True,
            timeout=timeout,
            env={"PATH": os.environ.get("PATH", ""), "PYTHONHASHSEED": "0"},
        )
        if completed.returncode != 0:
            raise BaselineError(f"incumbent failed on {item['id']}")
        output = json.loads(completed.stdout)
        for tree in output["trees"]:
            aggregate[item["id"]].append(
                record(
                    "environment-04-incumbent",
                    item["terminals"],
                    tree["parent"],
                    source_tag=tree.get("tag"),
                )
            )
    return aggregate


def merge(target: dict[str, list[dict]], source: dict[str, list[dict]]) -> None:
    for case_id, values in source.items():
        target[case_id].extend(values)


def nondominated(records: list[dict]) -> list[dict]:
    by_parent = {}
    for item in records:
        by_parent.setdefault(tuple(item["parent"]), item)
    ordered = sorted(by_parent.values(), key=lambda item: (item["L"], item["R"], item["method"]))
    result = []
    best_radius = math.inf
    seen_metric = set()
    for item in ordered:
        metric = (item["L"], item["R"])
        if item["R"] < best_radius and metric not in seen_metric:
            result.append(item)
            best_radius = item["R"]
            seen_metric.add(metric)
    return result


def main() -> int:
    args = arguments()
    instances = load_instances(args.dataset.resolve())
    union: dict[str, list[dict]] = {item["id"]: [] for item in instances}

    if args.classic:
        classic = json.loads(args.classic.read_text(encoding="utf-8"))
        for item in instances:
            if item["id"] in classic["cases"]:
                for existing in classic["cases"][item["id"]]:
                    union[item["id"]].append(
                        record(
                            "classic-frozen-union",
                            item["terminals"],
                            existing["parent"],
                            source_method=existing.get("method"),
                        )
                    )

    with tempfile.TemporaryDirectory(prefix="rcrst-author-input-") as directory:
        author_input = Path(directory) / "instances.in"
        write_author_input(author_input, instances)
        if not args.skip_pdii:
            merge(union, pdii_records(args.pdrev, author_input, instances, args.timeout))
        if not args.skip_mss:
            merge(union, mss_records(args.mss, author_input, instances, args.timeout))

    if args.incumbent:
        merge(union, incumbent_records(args.incumbent, instances, args.timeout))

    cases = {}
    for item in instances:
        case_id = item["id"]
        cases[case_id] = nondominated(union[case_id])
        if not cases[case_id]:
            raise BaselineError(f"empty union for {case_id}")
        if len(cases[case_id]) > 64:
            raise BaselineError(f"frontier exceeds 64 points for {case_id}")
        print(
            f"{case_id}: raw={len(union[case_id])} frontier={len(cases[case_id])}",
            flush=True,
        )

    components = []
    if args.classic:
        components.append("published classic terminal constructions")
    if not args.skip_pdii:
        components.append("official PD-II terminal output")
    if not args.skip_mss:
        components.append("official 2023 MSPD/MSS terminal output")
    if args.incumbent:
        components.append("internal Environment-04 predecessor")

    output = {
        "version": 2,
        "description": " + ".join(components),
        "cases": cases,
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(output, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
