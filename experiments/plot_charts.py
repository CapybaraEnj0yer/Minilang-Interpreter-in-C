#!/usr/bin/env python3
"""Generate Experiment B charts and include Experiment A when its CSV is available."""

from __future__ import annotations

import argparse
import csv
import statistics
from pathlib import Path

import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent
EXPERIMENTS = ROOT / "experiments"
EXP_A_CSV = EXPERIMENTS / "exp_a_raw.csv"
EXP_B_CSV = EXPERIMENTS / "exp_b_raw.csv"


def read_rows(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as csv_file:
        return list(csv.DictReader(csv_file))


def summarize_exp_b(rows: list[dict[str, str]]) -> tuple[list[int], list[float], list[float], list[float]]:
    groups: dict[int, list[dict[str, str]]] = {}
    for row in rows:
        groups.setdefault(int(row["iterations"]), []).append(row)
    iterations = sorted(groups)
    means = [
        statistics.mean(float(row["exec_time_ms"]) for row in groups[n])
        for n in iterations
    ]
    stddevs = [
        statistics.stdev(float(row["exec_time_ms"]) for row in groups[n])
        for n in iterations
    ]
    step_means = [
        statistics.mean(float(row["steps"]) for row in groups[n])
        for n in iterations
    ]
    return iterations, means, stddevs, step_means


def plot_exp_a_vs_b(ax, rows: list[dict[str, str]]) -> None:
    """Hook for Student 1's CSV: one row per source size with phase timings."""
    aliases = {
        "size": ("source_size", "statements", "num_statements", "size"),
        "lexer": ("lexer_time_ms", "lex_time_ms", "lexer_ms"),
        "parser": ("parser_time_ms", "parse_time_ms", "parser_ms"),
        "execution": ("execution_time_ms", "exec_time_ms", "execution_ms", "exec_ms"),
    }
    if not rows:
        raise ValueError(f"{EXP_A_CSV} contains no data rows")
    columns = {key.lower(): key for key in rows[0]}

    def find_column(aliases_for_field: tuple[str, ...], field: str) -> str:
        for candidate in aliases_for_field:
            if candidate in columns:
                return columns[candidate]
        raise ValueError(
            f"Experiment A CSV needs a {field} column; recognized: "
            + ", ".join(aliases_for_field)
        )

    size_column = find_column(aliases["size"], "source-size")
    phase_columns = {
        phase: find_column(aliases[phase], f"{phase}-time (ms)")
        for phase in ("lexer", "parser", "execution")
    }
    ordered = sorted(rows, key=lambda row: int(row[size_column]))
    sizes = [int(row[size_column]) for row in ordered]
    positions = list(range(len(sizes)))
    width = 0.24
    for offset, phase in enumerate(("lexer", "parser", "execution")):
        values = [float(row[phase_columns[phase]]) for row in ordered]
        ax.bar(
            [position + (offset - 1) * width for position in positions],
            values,
            width,
            label=f"Experiment A {phase.title()}",
        )
    ax.set_xticks(positions, [f"{size:,}" for size in sizes])
    ax.set_xlabel("Experiment A source statements")
    ax.set_ylabel("Time (ms)")
    ax.set_title("Experiment A phase timings")
    ax.grid(axis="y", alpha=0.25)
    ax.legend(loc="upper left", fontsize="small")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exp-a", type=Path, default=EXP_A_CSV,
                        help="Experiment A raw CSV; expected source size and phase-time columns")
    args = parser.parse_args()
    if not EXP_B_CSV.is_file():
        raise FileNotFoundError(f"Experiment B raw data not found: {EXP_B_CSV}")

    b_summary = summarize_exp_b(read_rows(EXP_B_CSV))

    iterations, means, stddevs, step_means = b_summary
    fig, ax = plt.subplots(figsize=(8, 5))
    ax.errorbar(iterations, means, yerr=stddevs, marker="o", capsize=5, linewidth=2)
    ax.set_xlabel("Loop iterations")
    ax.set_ylabel("Execution Time (ms)")
    ax.set_title("Experiment B: Loop Scaling (mean ± standard deviation)")
    ax.set_xticks(iterations, [f"{n:,}" for n in iterations])
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    loop_chart = EXPERIMENTS / "exp_b_loop_scaling.png"
    fig.savefig(loop_chart, dpi=160)
    plt.close(fig)
    print(f"Wrote {loop_chart}")

    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    if args.exp_a.is_file():
        plot_exp_a_vs_b(axes[0], read_rows(args.exp_a))
        axes[1].errorbar(
            iterations, means, yerr=stddevs, marker="o", capsize=5, linewidth=2
        )
        axes[1].set_xlabel("Experiment B loop iterations")
        axes[1].set_ylabel("Execution Time (ms)")
        axes[1].set_title("Experiment B execution")
        axes[1].set_xticks(iterations, [f"{n:,}" for n in iterations])
        axes[1].grid(True, alpha=0.3)
        fig.suptitle("Experiment A vs. Experiment B")
        chart_title = "Experiment A vs. Experiment B"
    else:
        plt.close(fig)
        fig, ax = plt.subplots(figsize=(9, 5))
        ax.plot(iterations, step_means, marker="o", linewidth=2, color="tab:purple")
        ax.set_xlabel("Loop iterations")
        ax.set_ylabel("Execution-step count")
        ax.set_title("Experiment B: Execution Steps vs. Loop Iterations")
        ax.set_xticks(iterations, [f"{n:,}" for n in iterations])
        ax.grid(True, alpha=0.3)
        ax.text(
            0.02,
            0.98,
            "Experiment A hook: provide experiments/exp_a_raw.csv with "
            "source_size/statements and lexer_time_ms, parser_time_ms, exec_time_ms.",
            transform=ax.transAxes,
            va="top",
            fontsize=8,
            bbox={"facecolor": "white", "alpha": 0.8, "edgecolor": "none"},
        )
        chart_title = "Experiment B execution steps (Experiment A pending)"
        fig.suptitle(chart_title)
    fig.tight_layout()
    comparison_chart = EXPERIMENTS / "exp_a_vs_b_comparison.png"
    fig.savefig(comparison_chart, dpi=160)
    plt.close(fig)
    print(f"Wrote {comparison_chart}")


if __name__ == "__main__":
    main()
