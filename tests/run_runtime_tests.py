#!/usr/bin/env python3
"""
CS3005 MiniLang - Student 3 Week 3 Automated Test Runner
Runs:
  - CLI mode & argument validation checks
  - All valid execution tests in tests/execution/*.ml against *.expected
  - All error & resource-limit tests in tests/errors/*.ml
  - End-to-end smoke checks on examples/*.ml
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path


def resolve_binary(explicit_path: str | None) -> Path:
    root = Path(__file__).resolve().parent.parent
    if explicit_path:
        return Path(explicit_path)
    candidates = [root / "bin" / "minilang", root / "bin" / "minilang.exe"]
    for cand in candidates:
        if cand.is_file():
            return cand
    return candidates[0]


def run_cli(binary: Path, args: list[str], cwd: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(binary), *args],
        cwd=str(cwd),
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=10,
    )


def norm_newlines(text: str) -> str:
    return text.replace("\r\n", "\n")


def main() -> int:
    parser = argparse.ArgumentParser(description="Run MiniLang Student 3 execution & error tests.")
    parser.add_argument("--bin", help="Path to compiled minilang executable", default=None)
    cli_args = parser.parse_args()

    root = Path(__file__).resolve().parent.parent
    binary = resolve_binary(cli_args.bin)
    if not binary.is_file():
        print(f"[ERROR] Binary not found: {binary}. Build first with 'make'.", file=sys.stderr)
        return 2

    passed = 0
    total = 0

    def check(name: str, ok: bool, detail: str = "") -> None:
        nonlocal passed, total
        total += 1
        if ok:
            passed += 1
            print(f"[PASS] {name}")
        else:
            msg = f" ({detail})" if detail else ""
            print(f"[FAIL] {name}{msg}")

    # 1. Execution tests (tests/execution/*.ml vs *.expected)
    section_stats: dict[str, list[int]] = {}

    def record(section: str, ok: bool) -> None:
        if section not in section_stats:
            section_stats[section] = [0, 0]
        section_stats[section][1] += 1
        if ok:
            section_stats[section][0] += 1

    exec_dir = root / "tests" / "execution"
    for ml_path in sorted(exec_dir.glob("*.ml")):
        exp_path = ml_path.with_suffix(".expected")
        if not exp_path.is_file():
            check(f"exec/{ml_path.name}", False, "missing .expected file")
            record("Execution", False)
            continue
        res = run_cli(binary, [str(ml_path)], root)
        expected = norm_newlines(exp_path.read_text(encoding="utf-8"))
        actual = norm_newlines(res.stdout)
        ok = (res.returncode == 0) and (actual == expected) and (res.stderr == "")
        detail = ""
        if not ok:
            detail = f"rc={res.returncode}, stdout={actual!r}, expected={expected!r}, stderr={res.stderr!r}"
        check(f"exec/{ml_path.name}", ok, detail)
        record("Execution", ok)

    # 2. Error & resource-limit tests (tests/errors/*.ml)
    err_dir = root / "tests" / "errors"
    error_specs: dict[str, tuple[list[str], int, str, bool]] = {
        # filename: (extra_flags, expected_nonzero(1)/zero(0), stderr_substr, require_empty_stdout)
        "empty_file.ml": ([], 0, "", True),
        "err_invalid_char.ml": ([], 1, "Lexical error", True),
        "err_unterminated_string.ml": ([], 1, "Lexical error", True),
        "err_bad_escape.ml": ([], 1, "Lexical error", True),
        "invalid_syntax.ml": ([], 1, "Syntax", True),
        "mid_expr_double_op.ml": ([], 1, "Syntax", True),
        "mid_expr_missing_rhs.ml": ([], 1, "Syntax", True),
        "mid_expr_unclosed_paren.ml": ([], 1, "Syntax", True),
        "err_unmatched_brace.ml": ([], 1, "Syntax", True),
        "err_early_print_before_syntax.ml": ([], 1, "Syntax", True),
        "err_undeclared_var.ml": ([], 1, "Runtime error", True),
        "err_var_after_block.ml": ([], 1, "Runtime error", True),
        "err_assign_undeclared.ml": ([], 1, "Runtime error", True),
        "err_duplicate_var.ml": ([], 1, "Runtime error", True),
        "err_duplicate_in_block.ml": ([], 1, "Runtime error", True),
        "err_div_zero.ml": ([], 1, "Runtime error", True),
        "err_non_finite_overflow.ml": ([], 1, "Runtime error", True),
        "err_infinite_loop.ml": (["--max-steps", "50"], 1, "Resource-limit error", True),
        "err_excessive_nesting.ml": ([], 1, "Maximum nesting depth", True),
    }

    for fname, (flags, exp_rc_sign, err_substr, empty_stdout) in error_specs.items():
        ml_path = err_dir / fname
        if not ml_path.is_file():
            check(f"errors/{fname}", False, "missing test file")
            record("Errors & Limits", False)
            continue
        res = run_cli(binary, [*flags, str(ml_path)], root)
        rc_ok = (res.returncode == 0) if exp_rc_sign == 0 else (res.returncode != 0)
        stderr_ok = (err_substr in res.stderr) if err_substr else True
        stdout_ok = (res.stdout == "") if empty_stdout else True
        ok = rc_ok and stderr_ok and stdout_ok
        detail = "" if ok else f"rc={res.returncode}, stdout={res.stdout!r}, stderr={res.stderr!r}"
        check(f"errors/{fname}", ok, detail)
        record("Errors & Limits", ok)

    # 3. CLI flag & missing-file checks
    cli_checks: list[tuple[str, list[str], bool, str]] = [
        ("cli/help", ["--help"], True, "Usage:"),
        ("cli/no_args", [], False, "File error"),
        ("cli/unknown_flag", ["--unknown-flag", "examples/factorial.ml"], False, "File error"),
        ("cli/missing_file", ["tests/errors/does_not_exist_999.ml"], False, "File error"),
        ("cli/max_steps_zero", ["--max-steps", "0", "examples/factorial.ml"], False, "Resource-limit error"),
        ("cli/max_steps_missing_val", ["--max-steps"], False, "File error"),
        ("cli/conflicting_modes", ["--tokens", "--ast", "examples/factorial.ml"], False, "File error"),
        ("cli/tokens_mode", ["--tokens", "examples/factorial.ml"], True, "LET"),
        ("cli/ast_mode", ["--ast", "examples/factorial.ml"], True, "Program"),
        ("cli/check_mode", ["--check", "examples/factorial.ml"], True, ""),
    ]

    for name, args, expect_zero, needle in cli_checks:
        res = run_cli(binary, args, root)
        rc_ok = (res.returncode == 0) if expect_zero else (res.returncode != 0)
        combined = res.stdout + res.stderr
        text_ok = (needle in combined) if needle else True
        ok = rc_ok and text_ok
        detail = "" if ok else f"rc={res.returncode}, out={combined!r}"
        check(name, ok, detail)
        record("CLI Flags", ok)

    # 4. Demo programs in examples/*.ml execute cleanly with exit code 0
    for demo_ml in sorted((root / "examples").glob("*.ml")):
        res = run_cli(binary, [str(demo_ml)], root)
        ok = (res.returncode == 0) and (res.stderr == "") and (len(res.stdout.strip()) > 0)
        detail = "" if ok else f"rc={res.returncode}, stdout={res.stdout!r}, stderr={res.stderr!r}"
        check(f"examples/{demo_ml.name}", ok, detail)
        record("Examples", ok)

    print("\n=== Student 3 Automated Suite Summary ===")
    print(f"{'Category':<18} {'Passed':>6} / {'Total':<6}")
    print("-" * 34)
    for sec, (sec_pass, sec_tot) in section_stats.items():
        print(f"{sec:<18} {sec_pass:>6} / {sec_tot:<6}")
    print("-" * 34)
    print(f"{'ALL':<18} {passed:>6} / {total:<6}")
    return 0 if passed == total else 1


if __name__ == "__main__":
    sys.exit(main())
