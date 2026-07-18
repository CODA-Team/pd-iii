#!/usr/bin/env python3
import json
import os
import pathlib
import subprocess
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOLVER = pathlib.Path(os.environ.get("RCRST_SOLVER", ROOT / "build" / "rcrst"))


def run(points, mode="quality", max_trees=64):
    payload = json.dumps(
        {"id": "test", "terminals": points, "max_trees": max_trees},
        separators=(",", ":"),
    )
    completed = subprocess.run(
        [str(SOLVER), "--mode", mode],
        input=payload + "\n",
        text=True,
        capture_output=True,
        check=True,
        timeout=20,
    )
    return json.loads(completed.stdout)["trees"]


def measure(points, parent):
    assert len(parent) == len(points)
    assert parent[0] == -1
    depth = [None] * len(points)
    depth[0] = 0
    total = 0
    for vertex in range(1, len(points)):
        p = parent[vertex]
        assert 0 <= p < len(points) and p != vertex
        total += abs(points[vertex][0] - points[p][0]) + abs(points[vertex][1] - points[p][1])
    for start in range(1, len(points)):
        chain = []
        seen = set()
        current = start
        while depth[current] is None:
            assert current not in seen
            seen.add(current)
            chain.append(current)
            current = parent[current]
        value = depth[current]
        while chain:
            child = chain.pop()
            p = parent[child]
            value += abs(points[child][0] - points[p][0]) + abs(points[child][1] - points[p][1])
            depth[child] = value
    return total, max(depth)


class SolverTests(unittest.TestCase):
    def check(self, points, mode="quality"):
        first = run(points, mode)
        second = run(points, mode)
        self.assertEqual(first, second)
        self.assertGreaterEqual(len(first), 1)
        self.assertLessEqual(len(first), 64)
        parents = set()
        for tree in first:
            parent = tuple(tree["parent"])
            self.assertNotIn(parent, parents)
            parents.add(parent)
            measure(points, parent)
        return first

    def test_singleton(self):
        self.assertEqual(run([[0, 0]])[0]["parent"], [-1])

    def test_ties_negative_collinear(self):
        self.check([[0, 0], [-4, 0], [-2, 0], [3, 0], [7, 0]])

    def test_small_exact(self):
        trees = self.check([[0, 0], [4, 1], [-3, 5], [7, -2], [-5, -4], [2, 8]])
        metrics = [measure([[0, 0], [4, 1], [-3, 5], [7, -2], [-5, -4], [2, 8]], t["parent"]) for t in trees]
        self.assertEqual(metrics, sorted(set(metrics)))

    def test_large_fast(self):
        points = [[i * 7919, (i * i * 104729) % 1000003] for i in range(256)]
        self.check(points, "fast")

    def test_int64_boundaries(self):
        self.check([
            [-(2**63), 0],
            [2**63 - 1, 0],
            [0, -(2**63)],
            [1, 2**63 - 1],
        ], "fast")

    def test_wide_coordinate_fallback(self):
        points = [[0, 0], [10**100, -10**120], [-10**90, 4]]
        trees = self.check(points, "quality")
        self.assertEqual(trees[0]["parent"], [-1, 0, 0])


if __name__ == "__main__":
    unittest.main()
