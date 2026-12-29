# MiniLang Interpreter in C11 â€” Technical Report

**Course:** CS 3005  
**Date:** December 2026  
**Team Members & Roles:**
- **Student 1 (Frontend & Lexer Lead):** Source buffer, tokenization, boundary hardening, `test_lexer_suite.c`, Experiment A, `LANGUAGE_GUIDE.md`
- **Student 2 (Parser & AST Lead):** AST representation, recursive-descent parser, syntax/error tests, expected outputs, README clean-clone check, Technical Report lead
- **Student 3 (Runtime, CLI & Integration Lead):** Error reporting, lexical environment, AST interpreter, CLI pipeline (`main.c`), execution/resource tests, Experiment B

---

## 1. Abstract
*(Brief 150â€“200 word summary of MiniLang, C11 implementation, strict compiler flags `-std=c11 -Wall -Wextra -Wpedantic -Werror`, ASan/UBSan verification, and key experimental findings.)*

## 2. System Architecture & Pipeline
MiniLang follows a four-stage execution pipeline:
`source -> lexer -> parser / AST -> interpreter`

- **Source & Tokenization (`src/source.c`, `src/token.c`, `src/lexer.c`):** Reads source files/strings and produces a token stream.
- **AST & Parsing (`src/ast.c`, `src/parser.c`):** Builds an abstract syntax tree via recursive descent.
- **Runtime & Environment (`src/environment.c`, `src/interpreter.c`, `src/error.c`):** Evaluates the AST with lexical scopes, error handling, and step limits.
- **CLI Integration (`src/main.c`):** Supports default execution as well as `--tokens`, `--ast`, `--check`, `--max-steps N`, and `--help`.

## 3. Lexical Analysis & Boundary Hardening (Student 1)

### 3.1 Source Buffer & Input Constraints (`src/source.c`)
MiniLang loads input programs into a bounded `SourceBuffer` abstraction (`source_from_file`, `source_from_string`, `source_free`) prior to tokenization:
- **Deterministic Bounds:** Input files exceeding `1,048,576` bytes (`1 MiB`) are rejected immediately with a `MINI_ERR_IO` diagnostic to prevent unbounded memory allocation on malformed inputs.
- **Line and Column Tracking:** Every token records 1-based `line` and `column` coordinates updated incrementally during single-pass scanning, enabling downstream parser and runtime diagnostics to pinpoint exact error locations across both `LF` and `CRLF` line endings.

### 3.2 Token Vocabulary & Maximal-Munch Scanning (`src/token.c`, `src/lexer.c`)
The lexer operates as a single-pass deterministic scanner (`lexer_next_token` / `lexer_tokenize_all`) that populates a dynamically resized `TokenArray` terminated by `TOKEN_EOF`:
- **Keywords vs. Identifiers:** Case-sensitive ASCII identifiers (`[A-Za-z_][A-Za-z0-9_]*`) are scanned first and classified against the reserved keywords (`let`, `if`, `else`, `while`, `print`, `true`, `false`).
- **Numeric Literals:** Parses integer and decimal floating-point literals into IEEE-754 `double` values while rejecting malformed trailing decimal points (such as `12.`) with `MINI_ERR_LEXICAL`.
- **String Literals & Escapes:** Supports double-quoted strings with standard escape sequences (`\n`, `\t`, `\r`, `\\`, `\"`). Unterminated strings and unrecognized escape sequences (such as `\q`) halt scanning immediately and emit `MINI_ERR_LEXICAL` with exact line/column coordinates.
- **Maximal-Munch Operators & Comments:** Two-character operators (`==`, `!=`, `<=`, `>=`, `&&`, `||`) take precedence over single-character prefixes (`=`, `!`, `<`, `>`), standalone `&` or `|` characters are rejected as invalid tokens, and `//` line comments plus whitespace are skipped cleanly.

### 3.3 Lexical Verification (`tests/lexical/test_lexer_suite.c`)
The standalone C11 lexical unit suite verifies **53 / 53** assertions under `-std=c11 -Wall -Wextra -Wpedantic -Werror` and `AddressSanitizer` / `UndefinedBehaviorSanitizer`:
- Valid keyword, identifier, integer/float literal, string escape, comment, and operator tokenization.
- Line and column accuracy across multi-line inputs and `CRLF`/`LF` line endings.
- Negative boundary coverage: empty input, unrecognized characters (`@`, `$`), standalone `&`/`|`, unterminated strings, invalid escape sequences, and oversized source files (`> 1 MiB`).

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
  - `./bin/minilang examples/calculator.ml` â†’ `Result: 33`
  - `./bin/minilang examples/factorial.ml` â†’ `Factorial: 120`

## 7. Experimental Evaluation
### 7.1 Experiment A â€” Lexer & Pipeline Scaling (Student 1)
To isolate frontend and straight-line pipeline throughput from loop iteration overhead, `experiments/scripts/bench_exp_a.c` generates synthetic MiniLang programs containing $N \in \{100, 1{,}000, 10{,}000\}$ sequential assignment statements (`let v_i = i * 2 + 1;`) and records wall-clock stage latencies across **7 independent trials per input size** (`experiments/data/exp_a_results.csv`, aggregated in `experiments/exp_a_raw.csv`).

| Assignments ($N$) | Tokens | AST Nodes | Lexer Mean (ms) | Parser Mean (ms) | Execution Mean (ms) | Total Mean (ms) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **100** | 611 | 405 | 0.0487 | 0.0264 | 0.0081 | 0.0831 |
| **1,000** | 6,011 | 4,005 | 0.3309 | 0.2058 | 0.0248 | 0.5615 |
| **10,000** | 60,011 | 40,005 | 3.0155 | 2.1906 | 0.2192 | 5.4253 |

**Key Findings:**
1. **Linear $O(N)$ Scaling:** Increasing source size by $100\times$ (from 100 to 10,000 statements; 611 to 60,011 tokens) scales total pipeline latency by $65.3\times$ (`0.0831 ms` to `5.4253 ms`), confirming linear time complexity with amortized $O(1)$ `TokenArray` growth.
2. **Frontend Dominance on Straight-Line Programs:** Without loop overhead, lexical analysis accounts for **55.6%â€“58.9%** of total execution time and recursive-descent parsing accounts for **31.8%â€“40.4%**, while single-pass AST evaluation accounts for only **4.0%â€“9.7%**.

### 7.2 Experiment B â€” Loop Scaling & Comparison (Student 3)
- **Raw & summary data:** 5 runs per iteration count (`exp_b_raw.csv`, `exp_b_summary.txt`, generated by `experiments/run_exp_b.py`).
- **Charts:** `exp_b_loop_scaling.png` and `exp_a_vs_b_comparison.png` (verify CSV path alignment with `experiments/data/exp_a_results.csv` before final regeneration).

## 8. Limitations, Lessons Learned & Conclusion
- **CSV naming alignment:** Confirm `plot_charts.py` reads `experiments/data/exp_a_results.csv` (or `exp_a_raw.csv`) so the combined chart reflects the latest `main` data.
- **Workflow & quality:** Strict C11 flags (`-Wall -Wextra -Wpedantic -Werror`), ASan/UBSan checks, and PR peer reviews kept `main` green across all three modules.


## 9. Team Contributions & AI-Use Statement

### 9.1 Contribution Record
| Student | Primary Responsibilities | Key Deliverables & Commits | Module Reviews & Verification |
| :--- | :--- | :--- | :--- |
| **Student 1** (CapybaraEnj0yer) | Source reader, lexical analyzer, token display, boundary hardening, automated lexer test suite, Experiment A scaling benchmarks, Language Guide, and Technical Report (§3 & §7.1) | Implemented src/source.c, src/token.c, and src/lexer.c (1-based line/column tracking, 1 MiB file guard, escape sequence validation); built 53-assertion 	ests/lexical/test_lexer_suite.c; ran Experiment A (experiments/scripts/bench_exp_a.c); authored docs/LANGUAGE_GUIDE.md and docs/TECHNICAL_REPORT.md (§3, §7.1, commit 3c2b4c5). | Reviewed and approved **PR #11** (eat/unified-make-test), verifying unified make test and make test-asan execution across all lexer, parser, and runtime suites under -std=c11 -Wall -Wextra -Wpedantic -Werror. |
| **Student 2** (Maksym) | *(To be filled by Student 2)* | | |
| **Student 3** (~Ss) | *(To be filled by Student 3)* | | |

### 9.2 AI-Use Statement
- **Tools Used:** Google Gemini (Student 1); *(Student 2 & Student 3 to list tools used)*.
- **Tasks Used For (Student 1):** Reviewing C11 edge cases in lexical analysis (numeric literal validation, escape sequences, and EOF column alignment), brainstorming boundary conditions for 	ests/lexical/test_lexer_suite.c, and structuring/proofreading docs/LANGUAGE_GUIDE.md and Technical Report §3 & §7.1.
- **Examples of Suggestions Checked, Corrected, or Rejected (Student 1):**
  - *Checked & Corrected:* Audited keyword documentation directly against src/lexer.c so the exact keyword set (let, if, else, while, print, 	rue, alse) matched the implementation.
  - *Rejected:* Rejected standard library shortcuts such as strtod without manual pre-validation because strtod accepts leading whitespace, hex floats ( x...), and inf/
an inputs that violate MiniLang's numeric literal rules; implemented explicit character-by-character scanning in src/lexer.c instead.
  - *Checked & Verified:* All benchmark numbers in §7.1 were taken strictly from local C clock measurements (experiments/data/exp_a_results.csv and experiments/exp_a_raw.csv).
- **Verification of Final Implementation:** All modules and tests were compiled locally with -std=c11 -Wall -Wextra -Wpedantic -Werror and AddressSanitizer/UndefinedBehaviorSanitizer (make test-asan), passing 53/53 lexer assertions, 6/6 parser assertions, 41/41 runtime assertions, and 48/48 automated integration tests with zero memory leaks or undefined behavior.
