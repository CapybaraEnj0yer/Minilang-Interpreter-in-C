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
*(Pending fill from Student 1: token types, boundary cases, escape/number/string handling, and `tests/lexical/test_lexer_suite.c` summary.)*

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
*(Pending fill from Student 3: lexical scope stack, short-circuit `&&`/`||`, `if`/`else`, `while` per-iteration scope, division-by-zero & `!isfinite` guards, and `--max-steps`.)*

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
| `tests/lexical/test_lexer_suite.c` | Lexer unit tests and boundary cases | ASan + UBSan | Pending fill | Add Student 1 count |
| `tests/execution/*` & extra `tests/errors/*` | Execution, branches, loops, `--max-steps`, resource limits | ASan + UBSan | Pending fill | Add Student 3 results |
| Experiments A & B | Timing trials, statistics, and comparison charts | CSV / scripts | Pending fill | Add Student 1 & 3 data |

### 6.2 Clean-Clone README Verification
- Cloned cleanly into `/tmp/minilang-clean-check` from GitHub.
- Built via `make clean && make asan` with zero warnings or errors under `-Werror`.
- Verified sample runs:
  - `./bin/minilang examples/calculator.ml` → `Result: 33`
  - `./bin/minilang examples/factorial.ml` → `Factorial: 120`

## 7. Experimental Evaluation
### 7.1 Experiment A — Lexer Timing (Student 1)
*(Pending fill: CSV table, summary statistics, and chart.)*

### 7.2 Experiment B — Runtime Timing (Student 3)
*(Pending fill: 5+ runs per loop count, summary statistics, and comparison charts for Experiments A & B.)*

## 8. Limitations, Lessons Learned & Conclusion
*(Pending fill: known limitations, Git/PR peer-review workflow lessons, and final summary.)*
