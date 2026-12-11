#!/usr/bin/env python3
"""
CS3005 MiniLang - Student 1 Deliverable
Experiment A Benchmark Generator:
Generates valid MiniLang source files with 100, 1,000, and 10,000 sequential assignments.
"""

from pathlib import Path

SIZES = [100, 1000, 10000]
OUTPUT_DIR = Path(__file__).resolve().parent.parent / "data"


def generate_program(num_assignments: int, out_path: Path) -> None:
    lines = [
        f"// Experiment A benchmark: {num_assignments} sequential assignments",
        "let x = 0;",
    ]
    lines.extend("x = x + 1;" for _ in range(num_assignments))
    lines.append("print(x);")
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> None:
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    for n in SIZES:
        target = OUTPUT_DIR / f"exp_a_{n}.ml"
        generate_program(n, target)
        print(f"Generated {target} ({n} assignment statements)")


if __name__ == "__main__":
    main()