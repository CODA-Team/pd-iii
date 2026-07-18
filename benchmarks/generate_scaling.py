#!/usr/bin/env python3
"""Deterministically generate multi-scale runtime/profile pointsets."""

import json
import math
import random
from pathlib import Path


OUT = Path(__file__).with_name("scaling_instances.jsonl")
SIZES = (64, 128, 256, 512, 1024, 2048)


def unique(points):
    seen = set()
    result = []
    for x, y in points:
        while (x, y) in seen:
            y += 1
        seen.add((x, y))
        result.append([x, y])
    return result


def uniform(n, rng):
    return unique((rng.randrange(10**7), rng.randrange(10**7)) for _ in range(n))


def clustered(n, rng):
    centers = ((0, 0), (10**7, 10**7), (0, 10**7), (10**7, 0))
    return unique(
        (
            centers[i % len(centers)][0] + rng.randrange(-100000, 100001),
            centers[i % len(centers)][1] + rng.randrange(-100000, 100001),
        )
        for i in range(n)
    )


def near_line(n, rng):
    return unique((i * 10007, rng.randrange(-100, 101)) for i in range(n))


def comb(n, rng):
    return unique((i * 5003, (1 if i % 2 else -1) * (500000 + rng.randrange(1000))) for i in range(n))


def radial(n, rng):
    points = [[0, 0]]
    for i in range(1, n):
        angle = 2.0 * math.pi * (i - 1) / max(1, n - 1)
        radius = 10**7 + rng.randrange(-1000, 1001)
        points.append([round(radius * math.cos(angle)), round(radius * math.sin(angle))])
    return unique(points)


def main():
    families = {
        "uniform": uniform,
        "cluster4": clustered,
        "near_line": near_line,
        "comb": comb,
        "radial": radial,
    }
    with OUT.open("w", encoding="utf-8") as stream:
        for n in SIZES:
            for offset, (name, generator) in enumerate(families.items()):
                rng = random.Random(0x05C0FFEE + 1009 * n + offset)
                item = {
                    "id": f"scale_{name}_n{n}",
                    "terminals": generator(n, rng),
                }
                stream.write(json.dumps(item, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
