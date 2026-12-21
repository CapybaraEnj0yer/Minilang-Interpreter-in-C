#!/usr/bin/env python3
"""Run the MiniLang loop-scaling benchmark and save raw measurements."""

from __future__ import annotations

import argparse
import csv
import statistics
import subprocess
import tempfile
import time
from pathlib import Path

ITERATIONS = (1_000, 10_000, 100_000)
RUNS = 5
MAX_STEPS = 5_000_000
ROOT = Path(__file__).resolve().parent.parent
RAW_CSV = ROOT / "experiments" / "exp_b_raw.csv"
SUMMARY = ROOT / "experiments" / "exp_b_summary.txt"


def find_binary(explicit_path: str | None) -> Path:
    if explicit_path:
        return Path(explicit_path).resolve()
    candidates = (ROOT / "bin" / "minilang", ROOT / "bin" / "minilang.exe")
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(f"MiniLang binary not found; tried: {', '.join(map(str, candidates))}")


def source_for(iterations: int) -> str:
    return (
        "let i = 0;\n"
        "let total = 0;\n"
        f"while (i < {iterations}) {{\n"
        "    total = total + i;\n"
        "    i = i + 1;\n"
        "}\n"
        "print(total);\n"
    )


def invoke(binary: Path, source_path: Path, limit: int) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(binary), "--max-steps", str(limit), str(source_path)],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
        timeout=120,
    )


def count_steps(binary: Path, source_path: Path, max_steps: int, expected_output: str) -> int:
    """Find the interpreter's exact statement/check count via its enforced limit."""
    upper = invoke(binary, source_path, max_steps)
    if upper.returncode != 0 or upper.stdout != expected_output or upper.stderr:
        raise RuntimeError(
            "Workload did not complete cleanly at the configured step limit "
            f"{max_steps}: rc={upper.returncode}, stdout={upper.stdout!r}, stderr={upper.stderr!r}"
        )

    low, high = 1, max_steps
    while low < high:
        middle = (low + high) // 2
        result = invoke(binary, source_path, middle)
        if result.returncode == 0:
            high = middle
        else:
            low = middle + 1

    # The interpreter rejects a step when steps >= max_steps before charging it;
    # therefore the smallest successful limit is the executed count plus one.
    steps = low - 1
    exact = invoke(binary, source_path, steps + 1)
    below = invoke(binary, source_path, steps) if steps > 0 else None
    if (
        exact.returncode != 0
        or exact.stdout != expected_output
        or exact.stderr
        or (below is not None and below.returncode == 0)
    ):
        raise RuntimeError(f"Could not verify exact execution-step count for {source_path.name}")
    return steps


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin", help="Path to the compiled MiniLang binary")
    parser.add_argument("--runs", type=int, default=RUNS, help="Measured trials per workload (minimum 5)")
    args = parser.parse_args()
    if args.runs < 5:
        parser.error("--runs must be at least 5")
    binary = find_binary(args.bin)
    if not binary.is_file():
        raise FileNotFoundError(f"MiniLang binary does not exist: {binary}")

    rows: list[dict[str, int | float]] = []
    with tempfile.TemporaryDirectory(prefix="minilang-exp-b-") as temp_dir:
        temp_path = Path(temp_dir)
        for iterations in ITERATIONS:
            source_path = temp_path / f"loop_{iterations}.ml"
            source_path.write_text(source_for(iterations), encoding="utf-8")
            expected_output = f"{iterations * (iterations - 1) // 2}\n"
            steps = count_steps(binary, source_path, MAX_STEPS, expected_output)
            for run_number in range(1, args.runs + 1):
                start = time.perf_counter()
                result = invoke(binary, source_path, MAX_STEPS)
                elapsed_ms = (time.perf_counter() - start) * 1_000
                if (
                    result.returncode != 0
                    or result.stdout != expected_output
                    or result.stderr
                ):
                    raise RuntimeError(
                        f"Benchmark failed for N={iterations}, run={run_number}: "
                        f"rc={result.returncode}, stdout={result.stdout!r}, stderr={result.stderr!r}"
                    )
                rows.append({
                    "iterations": iterations,
                    "run": run_number,
                    "exec_time_ms": elapsed_ms,
                    "steps": steps,
                })
                print(
                    f"N={iterations:>6} run={run_number} "
                    f"time={elapsed_ms:.6f} ms steps={steps}"
                )

    RAW_CSV.parent.mkdir(parents=True, exist_ok=True)
    with RAW_CSV.open("w", newline="", encoding="utf-8") as csv_file:
        writer = csv.DictWriter(
            csv_file, fieldnames=("iterations", "run", "exec_time_ms", "steps")
        )
        writer.writeheader()
        writer.writerows(rows)

    summary_lines = [
        "Experiment B: loop workload scaling",
        f"Trials per iteration count: {args.runs}",
        f"Execution command step limit: {MAX_STEPS}",
        "Time includes process startup, parsing, and execution; step counts are "
        "verified against the interpreter's --max-steps boundary.",
        "",
        f"{'Iterations':>12} {'Mean (ms)':>14} {'Std dev (ms)':>14} {'Steps':>12}",
        "-" * 56,
    ]
    print("\nExperiment B summary (sample standard deviation):")
    print(summary_lines[-2])
    print(summary_lines[-1])
    for iterations in ITERATIONS:
        times = [
            float(row["exec_time_ms"])
            for row in rows
            if row["iterations"] == iterations
        ]
        steps_values = {
            int(row["steps"]) for row in rows if row["iterations"] == iterations
        }
        mean_ms = statistics.mean(times)
        std_ms = statistics.stdev(times)
        steps = steps_values.pop()
        if steps_values:
            raise RuntimeError(f"Inconsistent step counts for N={iterations}")
        line = f"{iterations:>12,} {mean_ms:>14.6f} {std_ms:>14.6f} {steps:>12,}"
        print(line)
        summary_lines.append(line)
    SUMMARY.write_text("\n".join(summary_lines) + "\n", encoding="utf-8")
    print(f"\nWrote {RAW_CSV}")
    print(f"Wrote {SUMMARY}")


if __name__ == "__main__":
    main()
