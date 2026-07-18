#!/usr/bin/env python3
"""Independent certificate and boundary tests for certified mode."""

import json
import os
import pathlib
import random
import subprocess
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOLVER = pathlib.Path(os.environ.get("RCRST_SOLVER", ROOT / "build" / "rcrst"))


def distance(points, a, b):
    return (
        abs(points[a][0] - points[b][0])
        + abs(points[a][1] - points[b][1])
    )


def measure(points, parent):
    n = len(points)
    if len(parent) != n or parent[0] != -1:
        raise ValueError("invalid root")
    depth = [None] * n
    depth[0] = 0
    length = 0
    for child in range(1, n):
        p = parent[child]
        if isinstance(p, bool) or not isinstance(p, int):
            raise ValueError("noninteger parent")
        if p < 0 or p >= n or p == child:
            raise ValueError("invalid parent")
        length += distance(points, child, p)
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
            value += distance(points, child, parent[child])
            depth[child] = value
    return length, max(depth)


def canonical_prim(points):
    n = len(points)
    if n == 1:
        return [-1]
    infinity = None
    best = [infinity] * n
    parent = [-1] * n
    used = [False] * n
    best[0] = 0
    for _ in range(n):
        available = [v for v in range(n) if not used[v]]
        u = min(
            available,
            key=lambda v: (
                best[v] is None,
                best[v] if best[v] is not None else 0,
                v,
            ),
        )
        if best[u] is None:
            raise ValueError("disconnected metric")
        used[u] = True
        for v in range(n):
            if used[v] or v == u:
                continue
            edge = distance(points, u, v)
            if best[v] is None or edge < best[v]:
                best[v] = edge
                parent[v] = u
    return parent


def independent_factor_two_certificate(points):
    mst = canonical_prim(points)
    if len(points) == 1:
        return [-1], 0, 0
    mst_length = measure(points, mst)[0]
    delta = max(distance(points, 0, v) for v in range(len(points)))
    children = [[] for _ in points]
    for v in range(1, len(points)):
        children[mst[v]].append(v)
    order = []
    stack = [0]
    while stack:
        u = stack.pop()
        order.append(u)
        stack.extend(children[u])
    residual_height = [0] * len(points)
    parent = list(mst)
    for u in reversed(order):
        for v in children[u]:
            edge = distance(points, u, v)
            if edge + residual_height[v] <= delta:
                residual_height[u] = max(
                    residual_height[u],
                    edge + residual_height[v],
                )
            else:
                parent[v] = 0
    return parent, mst_length, delta


def invoke(points, max_trees=64):
    payload = json.dumps(
        {
            "id": "certificate-test",
            "terminals": points,
            "max_trees": max_trees,
        },
        separators=(",", ":"),
    ) + "\n"
    return subprocess.run(
        [str(SOLVER), "--mode", "certified"],
        input=payload,
        text=True,
        capture_output=True,
        timeout=30,
    )


class CertifiedModeTests(unittest.TestCase):
    def check_certificate(self, points, limit):
        completed = invoke(points, limit)
        self.assertEqual(completed.returncode, 0, completed.stderr)
        trees = json.loads(completed.stdout)["trees"]
        self.assertTrue(1 <= len(trees) <= limit)
        parents = [tuple(tree["parent"]) for tree in trees]
        self.assertEqual(len(parents), len(set(parents)))
        certificate, mst_length, delta = independent_factor_two_certificate(
            points
        )
        certificate_metric = measure(points, certificate)
        self.assertLessEqual(certificate_metric[0], 2 * mst_length)
        self.assertLessEqual(certificate_metric[1], 2 * delta)
        metrics = [measure(points, parent) for parent in parents]
        self.assertTrue(any(
            length <= certificate_metric[0]
            and radius <= certificate_metric[1]
            for length, radius in metrics
        ))
        self.assertTrue(all(
            tree["tag"].startswith("provably-good-")
            for tree in trees
        ))
        if limit == 1:
            self.assertEqual(parents, [tuple(certificate)])
            self.assertEqual(trees[0]["tag"], "provably-good-factor-two")
        return completed.stdout

    def test_random_exact_certificates_and_determinism(self):
        rng = random.Random(0xC0242026)
        for case in range(36):
            n = 1 + case % 24
            points = []
            used = set()
            while len(points) < n:
                point = (
                    rng.randrange(-10**9, 10**9),
                    rng.randrange(-10**9, 10**9),
                )
                if point not in used:
                    used.add(point)
                    points.append(list(point))
            for limit in (1, 2, 4, 64):
                with self.subTest(case=case, n=n, limit=limit):
                    first = self.check_certificate(points, limit)
                    second = self.check_certificate(points, limit)
                    self.assertEqual(first, second)

    def test_ties_collinear_and_signed64_boundaries(self):
        instances = [
            [[0, 0], [-4, 0], [-2, 0], [3, 0], [7, 0]],
            [[0, 0], [1, 1], [1, -1], [-1, 1], [-1, -1]],
            [
                [-(2**63), 0],
                [2**63 - 1, 0],
                [0, -(2**63)],
                [1, 2**63 - 1],
            ],
        ]
        for points in instances:
            for limit in (1, 2, 64):
                with self.subTest(points=points, limit=limit):
                    self.check_certificate(points, limit)

    def test_large_polynomial_path(self):
        for n in (64, 256, 1024):
            points = [
                [i * 1000003, (i * i * 104729) % 10000019]
                for i in range(n)
            ]
            with self.subTest(n=n):
                self.check_certificate(points, 64)

    def test_wide_coordinate_domain_is_explicitly_rejected(self):
        completed = invoke(
            [[0, 0], [10**100, -(10**120)], [-(10**90), 4]],
            1,
        )
        self.assertNotEqual(completed.returncode, 0)
        self.assertEqual(completed.stdout, "")
        self.assertIn(
            "certified mode requires signed-64-bit coordinates",
            completed.stderr,
        )

    def test_legacy_mode_alias_is_identical(self):
        points = [[0, 0], [4, 2], [-3, 5], [7, -1]]
        payload = json.dumps(
            {
                "id": "legacy-alias-test",
                "terminals": points,
                "max_trees": 64,
            },
            separators=(",", ":"),
        ) + "\n"
        certified = subprocess.run(
            [str(SOLVER), "--mode", "certified"],
            input=payload,
            text=True,
            capture_output=True,
            timeout=30,
        )
        legacy = subprocess.run(
            [str(SOLVER), "--mode", "provably-good"],
            input=payload,
            text=True,
            capture_output=True,
            timeout=30,
        )
        self.assertEqual(certified.returncode, 0, certified.stderr)
        self.assertEqual(legacy.returncode, 0, legacy.stderr)
        self.assertEqual(certified.stdout, legacy.stdout)


if __name__ == "__main__":
    unittest.main()
