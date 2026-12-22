# MiniLang Interpreter in C11 — Technical Report

**Course:** CS 3005  
**Date:** December 2026  
**Team Members & Roles:**
- **Student 1 (Frontend & Lexer Lead):** Source buffer, tokenization, boundary hardening, `test_lexer_suite.c`, Experiment A, `LANGUAGE_GUIDE.md`
- **Student 2 (Parser & AST Lead):** AST representation, recursive-descent parser, syntax/error tests, expected outputs, README clean-clone check, Technical Report lead
- **Student 3 (Runtime, CLI & Integration Lead):** Error reporting, lexical environment, AST interpreter, CLI pipeline (`main.c`), execution/resource tests, Experiment B

---

## 1. Abstract
*(Brief 150–200 word summary of MiniLang, C11 implementation, strict compiler flags `-std=c11 -Wall -Wextra -Wpedantic -Werror`, ASan/UBSan verification, and key experimental findings.)*

## 2. System Architecture & Pipeline
MiniLang follows a four-stage execution pipeline:
`source -> lexer -> parser / AST -> interpreter`

- **Source & Tokenization (`src/source.c`, `src/token.c`, `src/lexer.c`):** Reads source files/strings and produces a token stream.
- **AST & Parsing (`src/ast.c`, `src/parser.c`):** Builds an abstract syntax tree via recursive descent.
- **Runtime & Environment (`src/environment.c`, `src/interpreter.c`, `src/error.c`):** Evaluates the AST with lexical scopes, error handling, and step limits.
- **CLI Integration (`src/main.c`):** Supports default execution as well as `--tokens`, `--ast`, `--check`, `--max-steps N`, and `--help`.

## 3. Lexical Analysis & Boundary Hardening (Student 1)
- **Test suite:** `tests/lexical/test_lexer_suite.c` passes **53 / 53** assertions covering valid token rules, maximal-munch operators, string escapes, unterminated strings, bad escapes, invalid characters, and file-size bounds.
- **Documentation:** `docs/LANGUAGE_GUIDE.md` is complete and merged on `main` (file rules, comments/whitespace, case-sensitive identifiers and keywords, IEEE-754 double literals, string escapes, operator table, and uniform error format).
- **Artifacts on `main`:** `experiments/data/exp_a_results.csv` and `experiments/scripts/bench_exp_a.c`.

## 4. Parser, AST Design & Error Recovery (Student 2)
### 4.1 AST Representation & Ownership
- Read-only AST traversal during execution (`const ASTNode *`).
- Explicit allocation and cleanup via `ast_free(ASTNode *node)` on both success and error paths.

### 4.2 Recursive-Descent Grammar & Precedence
- Operator precedence handling (parentheses, unary `+`/`-`/`!`, multiplicative, additive, comparisons, logical operators).
- Statement parsing: variable declarations (`let`), assignments, `print(...)`, lexical blocks `{ ... }`, `if / else`, and `while`.

### 4.3 Mid-Expression Syntax Error Handling & ASan Verification
- Parser gracefully reports syntax errors and frees partially constructed AST nodes on early exit.
- Verified with `AddressSanitizer` and `UndefinedBehaviorSanitizer` (`-fsanitize=address,undefined`) with zero memory leaks or crashes.

## 5. Runtime Environment & Execution Semantics (Student 3)
- **Test suite:** `docs/student3_test_results.txt` records **45 / 45** passing tests across runtime execution, error cases, CLI flags, and example programs on `feat/exp-b-results` (no C source or header modifications).
- **Deliverables:** `experiments/run_exp_b.py`, `exp_b_raw.csv`, `exp_b_summary.txt`, `experiments/plot_charts.py`, `exp_b_loop_scaling.png`, and `exp_a_vs_b_comparison.png`.

## 6. Verification & Test Suite
### 6.1 Summary Test Matrix
| Suite / Case | What It Verifies | Mode / Flags | Status | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `tests/syntax/test_parser_suite.c` | Valid syntax, precedence, unary ops, blocks, and mid-expression syntax errors | `cc -std=c11 -Wall -Wextra -Wpedantic -Werror`, ASan + UBSan | Passed (6/6) | No leaks or crashes |
| `tests/errors/invalid_syntax.ml` | Missing semicolon after variable declaration | `./bin/minilang`, ASan + UBSan | Passed (`exit=1`) | Error message printed properly |
| `tests/errors/mid_expr_double_op.ml` | Operator error mid-expression (`10 + * 5`) | `./bin/minilang`, ASan + UBSan | Passed (`exit=1`) | Clean early exit |
| `tests/errors/mid_expr_missing_rhs.ml` | Missing right-hand side operand inside parentheses | `./bin/minilang`, ASan + UBSan | Passed (`exit=1`) | No memory leaks |
| `tests/errors/mid_expr_unclosed_paren.ml` | Unclosed parenthesis inside expression | `./bin/minilang`, ASan + UBSan | Passed (`exit=1`) | No memory leaks |
| `examples/*.ml` (8 demos) | End-to-end pipeline run vs `tests/expected/*.out` | `make clean && make asan` | Passed (8/8, `exit=0`) | Outputs match expected diffs |
| `tests/lexical/test_lexer_suite.c` | Lexer unit tests, boundary cases, escapes, and error handling | ASan + UBSan | Passed (53/53) | Student 1 |
| `docs/student3_test_results.txt` | Runtime, error, CLI, and example tests | ASan + UBSan | Passed (45/45) | Student 3 (`feat/exp-b-results`) |
| Experiments A & B | Timing trials, scaling stats, and comparison charts | CSV / Python scripts | Complete | Exp A: 7 trials/size; Exp B: 5 runs/loop count |

### 6.2 Clean-Clone README Verification
- Cloned cleanly into `/tmp/minilang-clean-check` from GitHub.
- Built via `make clean && make asan` with zero warnings or errors under `-Werror`.
- Verified sample runs:
  - `./bin/minilang examples/calculator.ml` → `Result: 33`
  - `./bin/minilang examples/factorial.ml` → `Factorial: 120`

## 7. Experimental Evaluation
### 7.1 Experiment A — Lexer & Pipeline Scaling (Student 1)
Measured across **7 trials per size** in `experiments/data/exp_a_results.csv` (`bench_exp_a.c`), exhibiting linear $O(N)$ scaling across all stages:
- **100 assignments (611 tokens, 405 AST nodes):** Lexer mean 0.0487 ms (median 0.0415 ms), Parser mean 0.0264 ms (median 0.0271 ms), Exec mean 0.0081 ms (median 0.0054 ms), Total mean 0.0831 ms.
- **1,000 assignments (6,011 tokens, 4,005 AST nodes):** Lexer mean 0.3309 ms (median 0.3418 ms), Parser mean 0.2058 ms (median 0.1946 ms), Exec mean 0.0248 ms (median 0.0227 ms), Total mean 0.5615 ms.
- **10,000 assignments (60,011 tokens, 40,005 AST nodes):** Lexer mean 3.0155 ms (median 2.9412 ms), Parser mean 2.1906 ms (median 2.1536 ms), Exec mean 0.2192 ms (median 0.2173 ms), Total mean 5.4253 ms.

### 7.2 Experiment B — Loop Scaling & Comparison (Student 3)
- **Raw & summary data:** 5 runs per iteration count (`exp_b_raw.csv`, `exp_b_summary.txt`, generated by `experiments/run_exp_b.py`).
- **Charts:** `exp_b_loop_scaling.png` and `exp_a_vs_b_comparison.png` (verify CSV path alignment with `experiments/data/exp_a_results.csv` before final regeneration).

## 8. Limitations, Lessons Learned & Conclusion
- **CSV naming alignment:** Confirm `plot_charts.py` reads `experiments/data/exp_a_results.csv` (or `exp_a_raw.csv`) so the combined chart reflects the latest `main` data.
- **Workflow & quality:** Strict C11 flags (`-Wall -Wextra -Wpedantic -Werror`), ASan/UBSan checks, and PR peer reviews kept `main` green across all three modules.