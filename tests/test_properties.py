#!/usr/bin/env python3
"""Property, exact-oracle, boundary, and mode tests for rcrst."""

import itertools
import heapq
import json
import os
import pathlib
import random
import subprocess
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOLVER = pathlib.Path(os.environ.get("RCRST_SOLVER", ROOT / "build" / "rcrst"))


def invoke(points, mode="quality", max_trees=64, extra=None):
    payload = {
        "metadata": extra if extra is not None else {"ignored": [1, {"x": True}]},
        "max_trees": max_trees,
        "terminals": points,
        "id": "property",
    }
    return subprocess.run(
        [str(SOLVER), "--mode", mode],
        input=json.dumps(payload, separators=(",", ":")) + "\n",
        text=True,
        capture_output=True,
        timeout=30,
    )


def invoke_raw(payload, arguments=("--mode", "quality")):
    return subprocess.run(
        [str(SOLVER), *arguments],
        input=payload,
        text=True,
        capture_output=True,
        timeout=30,
    )


def measure(points, parent):
    n = len(points)
    if len(parent) != n or parent[0] != -1:
        raise ValueError("malformed parent array")
    depth = [None] * n
    depth[0] = 0
    length = 0
    for child in range(1, n):
        p = parent[child]
        if isinstance(p, bool) or not isinstance(p, int):
            raise ValueError("noninteger parent")
        if p < 0 or p >= n or p == child:
            raise ValueError("parent outside tree")
        length += (
            abs(points[child][0] - points[p][0])
            + abs(points[child][1] - points[p][1])
        )
    for start in range(1, n):
        chain = []
        seen = set()
        current = start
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
            p = parent[child]
            value += (
                abs(points[child][0] - points[p][0])
                + abs(points[child][1] - points[p][1])
            )
            depth[child] = value
    return length, max(depth)


def portfolio(points, mode="quality", max_trees=64):
    completed = invoke(points, mode, max_trees)
    if completed.returncode:
        raise AssertionError(completed.stderr)
    output = json.loads(completed.stdout)
    trees = output["trees"]
    if not 1 <= len(trees) <= max_trees:
        raise AssertionError("portfolio size")
    parents = [tuple(tree["parent"]) for tree in trees]
    if len(parents) != len(set(parents)):
        raise AssertionError("duplicate topology")
    metrics = [measure(points, parent) for parent in parents]
    if metrics != sorted(set(metrics)):
        raise AssertionError("portfolio is not sorted and metric-unique")
    if any(
        any(
            other != point
            and other[0] <= point[0]
            and other[1] <= point[1]
            for other in metrics
        )
        for point in metrics
    ):
        raise AssertionError("portfolio contains a dominated metric")
    return parents, metrics


def nondominated(metrics):
    unique = set(metrics)
    return sorted(
        point
        for point in unique
        if not any(
            other != point
            and other[0] <= point[0]
            and other[1] <= point[1]
            for other in unique
        )
    )


def exact_frontier(points):
    """Enumerate every rooted orientation; suitable for n <= 6."""
    n = len(points)
    choices = [[p for p in range(n) if p != child] for child in range(1, n)]
    feasible = []
    for assignment in itertools.product(*choices):
        parent = (-1,) + assignment
        try:
            feasible.append(measure(points, parent))
        except ValueError:
            pass
    return nondominated(feasible)


def exact_frontier_prufer(points):
    """Enumerate all labeled trees from Prüfer codes; suitable for n <= 8."""
    n = len(points)
    feasible = []
    for sequence in itertools.product(range(n), repeat=max(0, n - 2)):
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

        adjacency = [[] for _ in points]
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
        feasible.append(measure(points, parent))
    return nondominated(feasible)


def weakly_dominates(frontier, reference):
    return all(
        any(a <= x and b <= y for a, b in frontier)
        for x, y in reference
    )


class ExactOracleTests(unittest.TestCase):
    def test_quality_matches_exhaustive_frontier(self):
        instances = [
            [[0, 0], [4, 1], [-3, 5], [7, -2], [-5, -4], [2, 8]],
            [[-8, 3], [0, 0], [1, 9], [11, 1], [5, -7], [-4, -6]],
            [[0, 0], [2, 3], [6, 3], [9, -2], [-1, -5], [-7, 4]],
        ]
        for points in instances:
            with self.subTest(points=points):
                _, observed = portfolio(points, "quality")
                self.assertEqual(observed, exact_frontier(points))

    def test_quality_matches_prufer_frontier_at_exact_cutoff(self):
        points = [
            [0, 0], [7, 1], [-4, 8], [12, -3],
            [-9, -6], [3, 14], [16, 9], [-13, 5],
        ]
        _, observed = portfolio(points, "quality")
        self.assertEqual(observed, exact_frontier_prufer(points))


class PropertyTests(unittest.TestCase):
    def test_random_validity_and_determinism_all_modes(self):
        rng = random.Random(20260718)
        for case in range(8):
            n = 2 + case
            points = []
            used = set()
            while len(points) < n:
                point = (rng.randrange(-50, 51), rng.randrange(-50, 51))
                if point not in used:
                    used.add(point)
                    points.append(list(point))
            for mode in ("fast", "balanced", "quality"):
                with self.subTest(case=case, mode=mode):
                    first = portfolio(points, mode)
                    second = portfolio(points, mode)
                    self.assertEqual(first, second)

    def test_manhattan_isometries_and_positive_scale(self):
        points = [[0, 0], [4, 1], [-3, 5], [7, -2], [-5, -4], [2, 8]]
        _, base = portfolio(points, "quality")
        variants = [
            ([[x + 10**12, y - 10**12] for x, y in points], 1),
            ([[-x, y] for x, y in points], 1),
            ([[y, x] for x, y in points], 1),
            ([[7 * x, 7 * y] for x, y in points], 7),
        ]
        for transformed, scale in variants:
            with self.subTest(scale=scale, transformed=transformed):
                _, observed = portfolio(transformed, "quality")
                self.assertEqual(
                    observed,
                    [(scale * length, scale * radius) for length, radius in base],
                )

    def test_mode_frontiers_are_real_tradeoffs(self):
        points = [
            [0, 0], [17, 4], [-8, 21], [31, -6], [-19, -13], [6, 28],
            [22, 19], [-27, 8], [3, -24], [38, 11], [-13, 35], [15, -31],
        ]
        _, fast = portfolio(points, "fast")
        _, balanced = portfolio(points, "balanced")
        _, quality = portfolio(points, "quality")
        self.assertTrue(weakly_dominates(balanced, fast))
        self.assertTrue(weakly_dominates(quality, balanced))
        self.assertGreater(len({tuple(fast), tuple(balanced), tuple(quality)}), 1)


class BoundaryTests(unittest.TestCase):
    def test_max_trees_is_respected(self):
        points = [[0, 0], [8, 1], [-4, 9], [13, -7], [-11, -3], [3, 15]]
        for limit in (1, 2, 3):
            with self.subTest(limit=limit):
                parents, _ = portfolio(points, "quality", limit)
                self.assertLessEqual(len(parents), limit)

    def test_max_trees_grid_in_every_mode(self):
        points = [
            [i * 7919, (i * i * 104729) % 1000003]
            for i in range(12)
        ]
        for mode in ("fast", "balanced", "quality"):
            for limit in (1, 2, 4, 8, 16, 64):
                with self.subTest(mode=mode, limit=limit):
                    parents, _ = portfolio(points, mode, limit)
                    self.assertLessEqual(len(parents), limit)

    def test_truncated_portfolio_preserves_mode_coverage(self):
        points = [
            [17 * i - 54, (i % 3) - 1]
            for i in range(18)
        ]
        _, fast = portfolio(points, "fast", 8)
        _, balanced = portfolio(points, "balanced", 8)
        _, quality = portfolio(points, "quality", 8)
        self.assertTrue(weakly_dominates(balanced, fast))
        self.assertTrue(weakly_dominates(quality, balanced))

    def test_duplicate_terminal_rejected(self):
        completed = invoke([[0, 0], [1, 2], [0, 0]], "fast")
        self.assertNotEqual(completed.returncode, 0)
        self.assertIn("duplicate terminal", completed.stderr)

    def test_invalid_mode_rejected(self):
        completed = invoke([[0, 0]], "turbo")
        self.assertNotEqual(completed.returncode, 0)
        self.assertIn("invalid mode", completed.stderr)

    def test_json_integer_and_coordinate_boundaries(self):
        points = [
            [-(2**63), -(2**63)],
            [2**63 - 1, 2**63 - 1],
            [-(2**63), 2**63 - 1],
            [2**63 - 1, -(2**63)],
        ]
        parents, metrics = portfolio(points, "fast")
        self.assertTrue(parents)
        self.assertTrue(all(length >= radius >= 0 for length, radius in metrics))

    def test_arbitrary_precision_coordinate_fallback(self):
        points = [[0, 0], [10**500, -(10**700)], [-(10**600), 7]]
        parents, _ = portfolio(points, "quality")
        self.assertEqual(parents, [(-1, 0, 0)])

    def test_trailing_or_incomplete_json_rejected(self):
        malformed = (
            '{"terminals":[[0,0]]} {"terminals":[[1,1]]}\n',
            '{"terminals":[[0,0],',
            '{"id":"missing-terminals"}\n',
            '{"terminals":[]}\n',
        )
        for payload in malformed:
            with self.subTest(payload=payload):
                completed = invoke_raw(payload)
                self.assertNotEqual(completed.returncode, 0)
                self.assertEqual(completed.stdout, "")
                self.assertTrue(completed.stderr.startswith("rcrst: "))

    def test_noninteger_coordinates_rejected(self):
        malformed = (
            '{"terminals":[[0.5,0],[1,1]]}\n',
            '{"terminals":[[true,0],[1,1]]}\n',
            '{"terminals":[["0",0],[1,1]]}\n',
        )
        for payload in malformed:
            with self.subTest(payload=payload):
                completed = invoke_raw(payload)
                self.assertNotEqual(completed.returncode, 0)
                self.assertEqual(completed.stdout, "")

    def test_diagnostics_are_stderr_only(self):
        payload = (
            '{"id":"diagnostic","terminals":'
            '[[0,0],[4,1],[-3,5],[7,-2]],"max_trees":8}\n'
        )
        plain = invoke_raw(payload)
        diagnostic = invoke_raw(
            payload, ("--mode", "quality", "--diagnostics")
        )
        self.assertEqual(plain.returncode, 0)
        self.assertEqual(diagnostic.returncode, 0)
        self.assertEqual(diagnostic.stdout, plain.stdout)
        record = json.loads(diagnostic.stderr)
        self.assertEqual(record["n"], 4)
        self.assertEqual(record["returned_trees"], len(json.loads(
            diagnostic.stdout
        )["trees"]))
        for key in (
            "parsing_ms",
            "preprocessing_ms",
            "anchors_ms",
            "search_ms",
            "filtering_ms",
            "serialization_ms",
        ):
            self.assertGreaterEqual(record[key], 0)


if __name__ == "__main__":
    unittest.main()
