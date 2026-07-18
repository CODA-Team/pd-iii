#!/usr/bin/env python3
"""Generate paper-facing CSV and Markdown only from results/raw."""

from __future__ import annotations

import csv
import json
import pathlib
import statistics
from collections import defaultdict


ROOT = pathlib.Path(__file__).resolve().parents[1]
RAW = ROOT / "results" / "raw"
TABLES = ROOT / "results" / "tables"


def display_mode(mode: str) -> str:
    """Return the public name without rewriting frozen raw mode keys."""
    return "certified" if mode == "provably-good" else mode


def load_jsonl(name: str) -> list[dict]:
    path = RAW / name
    return [
        json.loads(line)
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]


def load_json(name: str) -> dict:
    return json.loads((RAW / name).read_text(encoding="utf-8"))


def write_csv(name: str, fieldnames: list[str], rows: list[dict]) -> None:
    TABLES.mkdir(parents=True, exist_ok=True)
    with (TABLES / name).open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(
            stream, fieldnames=fieldnames, lineterminator="\n"
        )
        writer.writeheader()
        writer.writerows(rows)


def comparison_table() -> None:
    metadata = load_json("hypervolume_metadata.json")["cases"]
    rows = []
    for record in load_jsonl("comparison_28.jsonl"):
        if record["repeat"] != 1:
            continue
        case = metadata[record["case_id"]]
        mode_hv = case["modes"][record["mode"]]
        rows.append(
            {
                "case_id": record["case_id"],
                "n": record["n"],
                "mode": record["mode"],
                "relation_published_union": record["reference_relations"][
                    "published-union"
                ],
                "relation_pdii": record["reference_relations"][
                    "pdii-author-terminal"
                ],
                "relation_mspd_mss": record["reference_relations"][
                    "mspd-mss-2023-terminal"
                ],
                "portfolio_size": record["portfolio_size"],
                "wall_time_ms": f"{record['wall_time_ms']:.6f}",
                "peak_rss_bytes": record["peak_rss_bytes"],
                "corner_L": case["corner"]["L"],
                "corner_R": case["corner"]["R"],
                "normalized_hv_delta": f"{mode_hv['normalized_delta']:.15g}",
            }
        )
    write_csv(
        "comparison_28.csv",
        [
            "case_id",
            "n",
            "mode",
            "relation_published_union",
            "relation_pdii",
            "relation_mspd_mss",
            "portfolio_size",
            "wall_time_ms",
            "peak_rss_bytes",
            "corner_L",
            "corner_R",
            "normalized_hv_delta",
        ],
        rows,
    )


def heldout_table() -> None:
    rows = []
    for record in load_jsonl("heldout_50.jsonl"):
        rows.append(
            {
                "case_id": record["case_id"],
                "n": record["n"],
                "mode": record["mode"],
                "repeat": record["repeat"],
                "valid": record["valid"],
                "portfolio_size": record["portfolio_size"],
                "wall_time_ms": f"{record['wall_time_ms']:.6f}",
                "peak_rss_bytes": record["peak_rss_bytes"],
            }
        )
    write_csv(
        "heldout_50.csv",
        [
            "case_id",
            "n",
            "mode",
            "repeat",
            "valid",
            "portfolio_size",
            "wall_time_ms",
            "peak_rss_bytes",
        ],
        rows,
    )


def scaling_table() -> None:
    rows = []
    for record in load_jsonl("scaling_n2048.jsonl"):
        rows.append(
            {
                "case_id": record["case_id"],
                "n": record["n"],
                "mode": record["mode"],
                "repeat": record["repeat"],
                "valid": record["valid"],
                "portfolio_size": record["portfolio_size"],
                "wall_time_ms": f"{record['wall_time_ms']:.6f}",
                "peak_rss_bytes": record["peak_rss_bytes"],
            }
        )
    write_csv(
        "scaling_n2048.csv",
        [
            "case_id",
            "n",
            "mode",
            "repeat",
            "valid",
            "portfolio_size",
            "wall_time_ms",
            "peak_rss_bytes",
        ],
        rows,
    )


def certificate_table() -> None:
    rows = []
    for record in load_jsonl("certificates.jsonl"):
        certificate = record["certificate"]
        rows.append(
            {
                "dataset": record["dataset"],
                "case_id": record["case_id"],
                "n": record["n"],
                "M": record["M"],
                "Delta": record["Delta"],
                "H": record["H"],
                "L": certificate["L"],
                "R": certificate["R"],
                "L_over_M": certificate["L_over_M"]["decimal"],
                "R_over_Delta": certificate["R_over_Delta"]["decimal"],
                "c_I": certificate["c_I"]["decimal"],
                "returned_status": record["returned_status"],
            }
        )
    write_csv(
        "certificates.csv",
        [
            "dataset",
            "case_id",
            "n",
            "M",
            "Delta",
            "H",
            "L",
            "R",
            "L_over_M",
            "R_over_Delta",
            "c_I",
            "returned_status",
        ],
        rows,
    )


def exact_table() -> None:
    rows = []
    for record in load_jsonl("exact_small.jsonl"):
        for mode, details in record["modes"].items():
            run = details["run"]
            rows.append(
                {
                    "case_id": record["case_id"],
                    "n": record["n"],
                    "labeled_trees_enumerated": record["labeled_trees_enumerated"],
                    "oracle_points": len(record["oracle_frontier"]),
                    "oracle_wall_time_ms": f"{record['oracle_wall_time_ms']:.6f}",
                    "mode": mode,
                    "relation_to_oracle": details["relation_to_oracle"],
                    "missing_oracle_points": len(details["missing_oracle_points"]),
                    "portfolio_size": run["portfolio_size"],
                    "solver_wall_time_ms": f"{run['wall_time_ms']:.6f}",
                }
            )
    write_csv(
        "exact_small.csv",
        [
            "case_id",
            "n",
            "labeled_trees_enumerated",
            "oracle_points",
            "oracle_wall_time_ms",
            "mode",
            "relation_to_oracle",
            "missing_oracle_points",
            "portfolio_size",
            "solver_wall_time_ms",
        ],
        rows,
    )


def ablation_table() -> None:
    rows = []
    for record in load_jsonl("ablation_compact.jsonl"):
        rows.append(
            {
                "variant": record["variant"],
                "case_id": record["case_id"],
                "n": record["n"],
                "relation_to_reference": record["relation_to_reference"],
                "portfolio_size": record["portfolio_size"],
                "wall_time_ms": f"{record['wall_time_ms']:.6f}",
                "peak_rss_bytes": record["peak_rss_bytes"],
                "normalized_hv_delta": (
                    f"{record['hypervolume']['normalized_delta']:.15g}"
                ),
            }
        )
    write_csv(
        "ablation_compact.csv",
        [
            "variant",
            "case_id",
            "n",
            "relation_to_reference",
            "portfolio_size",
            "wall_time_ms",
            "peak_rss_bytes",
            "normalized_hv_delta",
        ],
        rows,
    )


def markdown_summary() -> None:
    comparison = load_json("comparison_28_summary.json")
    heldout = load_json("heldout_50_summary.json")
    certificates = load_json("certificates_summary.json")
    exact = load_json("exact_small_summary.json")
    ablation = load_json("ablation_compact_summary.json")
    scaling = load_jsonl("scaling_n2048.jsonl")
    grouped: dict[tuple[str, int], list[dict]] = defaultdict(list)
    for record in scaling:
        grouped[(record["mode"], record["n"])].append(record)

    lines = [
        "# Generated result summary",
        "",
        "This file is generated exclusively from `results/raw/`.",
        "",
        "## 28-case comparison",
        "",
        "| Mode | Dominance | Tie | Mixed | Loss | HV delta (sum) | HV delta (mean) |",
        "|---|---:|---:|---:|---:|---:|---:|",
    ]
    for mode in ("provably-good", "fast", "balanced", "quality"):
        counts = comparison["relation_counts"][mode]
        hv = comparison["normalized_hypervolume"][mode]
        lines.append(
            f"| {display_mode(mode)} | {counts.get('dominance', 0)} | "
            f"{counts.get('tie', 0)} | {counts.get('mixed', 0)} | "
            f"{counts.get('loss', 0)} | "
            f"{hv['sum_of_per_case_deltas']:.4f} | "
            f"{hv['mean_of_per_case_deltas']:.4f} |"
        )
    lines.extend(
        [
            "",
            "The sum and mean columns are different aggregations of the same "
            "per-case values and must not be compared without their labels.",
            "",
            "## Direct published-method coverage",
            "",
            "| Mode | Reference | Dominance | Tie | Mixed | Loss |",
            "|---|---|---:|---:|---:|---:|",
        ]
    )
    labels = {
        "published-union": "Published union",
        "pdii-author-terminal": "PD-II",
        "mspd-mss-2023-terminal": "MSPD/MSS",
    }
    for mode in ("provably-good", "fast", "balanced", "quality"):
        for reference, counts in comparison[
            "relation_counts_by_reference"
        ][mode].items():
            lines.append(
                f"| {display_mode(mode)} | {labels[reference]} | "
                f"{counts.get('dominance', 0)} | "
                f"{counts.get('tie', 0)} | "
                f"{counts.get('mixed', 0)} | "
                f"{counts.get('loss', 0)} |"
            )
    lines.extend(
        [
            "",
            "## Held-out coverage",
            "",
            "| Transition | Dominance | Tie | Mixed | Loss |",
            "|---|---:|---:|---:|---:|",
        ]
    )
    for transition, counts in heldout["transition_counts"].items():
        displayed_transition = transition.replace(
            "provably-good", "certified"
        )
        lines.append(
            f"| {displayed_transition} | {counts.get('dominance', 0)} | "
            f"{counts.get('tie', 0)} | {counts.get('mixed', 0)} | "
            f"{counts.get('loss', 0)} |"
        )
    lines.extend(
        [
            "",
            "## Scaling at n=2048",
            "",
            "| Mode | Invocation median (ms) | Invocation max (ms) | "
            "Median trees | Peak RSS (MiB) |",
            "|---|---:|---:|---:|---:|",
        ]
    )
    for mode in ("provably-good", "fast", "balanced", "quality"):
        records = grouped[(mode, 2048)]
        lines.append(
            f"| {display_mode(mode)} | "
            f"{statistics.median(r['wall_time_ms'] for r in records):.3f} | "
            f"{max(r['wall_time_ms'] for r in records):.3f} | "
            f"{statistics.median(r['portfolio_size'] for r in records):.1f} | "
            f"{max(r['peak_rss_bytes'] for r in records) / 1048576:.3f} |"
        )
    lines.extend(
        [
            "",
            "## Validation bundle",
            "",
            f"- Certificates: {certificates['cases']} cases, "
            f"{certificates['failures']} failures; "
            f"{certificates['original']} original certificates and "
            f"{certificates['dominator']} Pareto dominators.",
            f"- Exact-small: {exact['cases']} cases; quality exactly matches "
            f"the oracle: `{str(exact['all_quality_exact']).lower()}`.",
            f"- Compact ablation: {len(ablation['variants'])} variants, "
            f"{ablation['failures']} failures.",
            "",
        ]
    )
    (TABLES / "SUMMARY.md").write_text("\n".join(lines), encoding="utf-8")


def main() -> None:
    comparison_table()
    heldout_table()
    scaling_table()
    certificate_table()
    exact_table()
    ablation_table()
    markdown_summary()


if __name__ == "__main__":
    main()
