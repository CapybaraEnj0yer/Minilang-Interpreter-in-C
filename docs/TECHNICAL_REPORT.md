# MiniLang Interpreter in C11 — Technical Report

**Course:** CS 3005  
**Date:** December 2026  

**Team Members & Roles:**

- **Student 1 — Gizem (Frontend & Lexer Lead):** Source buffer, tokenization, boundary hardening, `test_lexer_suite.c`, Experiment A (`gen_exp_a.py`, `bench_exp_a.c`), `LANGUAGE_GUIDE.md`
- **Student 2 — Shugyla (Parser & AST Lead):** AST representation, recursive-descent parser, syntax/error tests, 8 demonstration programs (`examples/`), clean-clone README verification, Technical Report lead
- **Student 3 — Maksym (Runtime, CLI & Integration Lead):** Error reporting, lexical environment, AST interpreter, CLI pipeline (`main.c`), `Makefile` build/test automation, execution/resource tests, Experiment B (`run_exp_b.py`, `plot_charts.py`)

---

## 1. Abstract

MiniLang is a compact imperative programming language implemented from scratch in ISO C11 without external parser generators or expression-evaluation libraries. The interpreter processes `.ml` source files through a four-stage pipeline—file loading (`source`), lexical scanning (`lexer`), recursive-descent parsing into a tagged-union abstract syntax tree (`parser`/`ast`), and tree-walking execution over a linked lexical-scope stack (`environment`/`interpreter`)—with uniform `file:line:col` source-caret diagnostics (`error`) and explicit memory-ownership contracts across all nine modules. All code compiles cleanly under `-std=c11 -Wall -Wextra -Wpedantic -Werror` and passes AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) checks with zero memory leaks. Automated verification covers 53 lexical assertions, 6 parser assertions, 41 runtime unit assertions, and 48 CLI/integration checks across valid execution, short-circuit `&&`/`||`, block shadowing, division-by-zero and non-finite checks, `--max-steps` loop termination, and syntax-error suppression before execution. Experimental benchmarks demonstrate $O(N)$ scaling with source size in straight-line programs (Experiment A: 55.6%–58.9% lexer, 31.8%–40.4% parser, 4.0%–9.7% execution) versus execution-dominated scaling in loop-intensive workloads (Experiment B: 4,004 to 400,004 steps across 1,000–100,000 iterations at constant source size).

---

## 2. System Architecture & Pipeline

MiniLang follows a strictly decoupled four-stage pipeline orchestrated by `src/main.c`:

```text
.ml file -> [source_load_file] -> SourceBuffer -> [lexer_tokenize] -> TokenList
         -> [parse_tokens]     -> ASTNode*     -> [interpreter_execute] -> stdout
```

No execution begins until both lexical analysis and full-program parsing succeed with zero errors, guaranteeing that a syntax error anywhere in a file prevents earlier statements (such as `print(...)`) from running.

### 2.1 Module Breakdown & Memory Ownership

| Module Pair | Lead Owner | Reviewer | Memory Ownership Contract |
| :--- | :--- | :--- | :--- |
| `main.c` | Student 3 — Maksym | Student 1 — Gizem | Owns top-level lifecycle (`SourceBuffer`, `TokenList`, `ASTNode*`, `Environment`); cleans up via `goto cleanup` on every exit path. |
| `source.h` / `.c` | Student 1 — Gizem | Student 2 — Shugyla | Allocates `SourceBuffer` (`filename`, `content`, `line_offsets`); freed via `source_free()`. |
| `token.h` / `.c` | Student 1 — Gizem | Student 2 — Shugyla | `TokenList` owns heap-allocated `lexeme` strings and item array; freed via `token_list_free()`. |
| `lexer.h` / `.c` | Student 1 — Gizem | Student 2 — Shugyla | Appends tokens into `TokenList`; frees partial tokens immediately on lexical error. |
| `ast.h` / `.c` | Student 2 — Shugyla | Student 3 — Maksym | AST owns duplicated identifier/string-literal copies and child arrays; freed recursively via `ast_free()`. |
| `parser.h` / `.c` | Student 2 — Shugyla | Student 3 — Maksym | Builds `ASTNode*` from `TokenList`; frees partial AST immediately on syntax or nesting-depth error. |
| `environment.h` / `.c` | Student 3 — Maksym | Student 1 — Gizem | Owns linked `Scope` frames and duplicated variable names; pops block frames on block exit and frees all on `env_free()`. |
| `interpreter.h` / `.c` | Student 3 — Maksym | Student 1 — Gizem | Traverses `const ASTNode *` read-only; mutates only `Environment` and writes diagnostics to `MiniError`. |
| `error.h` / `.c` | Student 3 — Maksym | Student 1 — Gizem | Stateless formatting utility; borrows `const struct SourceBuffer *` without taking ownership. |

### 2.2 CLI Modes & Supported Language Features

The `minilang` executable exposes six command-line modes validated in `src/main.c`:

| Invocation | Behavior | Exit Code |
| :--- | :--- | :--- |
| `minilang <program.ml>` | Load, lex, parse complete AST, and execute program | `0` on success; nonzero on error |
| `minilang --tokens <program.ml>` | Run lexer only and print formatted token table | `0` on valid tokens; nonzero on error |
| `minilang --ast <program.ml>` | Lex and parse into AST; print indented tree without executing | `0` on valid syntax; nonzero on error |
| `minilang --check <program.ml>` | Verify lexical and syntactic validity without executing | `0` on valid syntax; nonzero on error |
| `minilang --max-steps <N> <program.ml>` | Override default execution step budget (`1000000`) | `0` on completion; nonzero on limit/error |
| `minilang --help` | Display usage summary and supported flags | `0` |

---

## 3. Lexical Analysis & Boundary Hardening (Student 1 — Gizem)

### 3.1 Source Buffer & Input Constraints (`src/source.c`)

MiniLang loads input programs into a bounded `SourceBuffer` (`source_load_file`, `source_load_string`, `source_free`) prior to tokenization:

- **Deterministic Bounds:** Input files exceeding `MINILANG_MAX_SOURCE_SIZE` (`1,048,576` bytes / 1 MiB) and directories are rejected immediately with `ERR_FILE` before scanning begins. Empty files (0 bytes) succeed with `content = ""` and `line_count = 1`.
- **Line and Column Tracking:** `source_get_line_col` resolves byte offsets via binary search over `line_offsets`, and `source_get_line_text` extracts 1-based lines (stripping trailing `\r` and `\n`) for diagnostic caret rendering across both LF and CRLF line endings.

### 3.2 Token Vocabulary & Maximal-Munch Scanning (`src/token.c`, `src/lexer.c`)

The lexer (`lexer_tokenize`) performs single-pass deterministic scanning over `SourceBuffer` and populates a dynamically resized `TokenList` always terminated by `TOK_EOF`:

- **Keywords vs. Identifiers:** Case-sensitive ASCII identifiers (`[A-Za-z_][A-Za-z0-9_]*`) are scanned first and classified against the five reserved keywords: `let`, `if`, `else`, `while`, and `print` (`TOK_LET`, `TOK_IF`, `TOK_ELSE`, `TOK_WHILE`, `TOK_PRINT`); all other valid identifiers emit `TOK_IDENTIFIER`.
- **Numeric Literals:** Validates integer and decimal syntax character by character first (rejecting malformed numbers such as `3.` or `.5` and trailing identifier suffixes such as `2value` or `3.14abc`, as well as preventing `strtod` from accepting leading whitespace, `0x` hex floats, or `inf`/`nan`), then converts via `strtod` while rejecting `ERANGE`/non-finite overflows with `ERR_LEXICAL`.
- **String Literals & Escapes:** Supports double-quoted strings for `print(...)` with escape validation for `\n`, `\t`, `\"`, and `\\`. Unterminated strings (hitting raw `\n`, `\r`, or EOF) and unsupported escape sequences (such as `\q`) halt scanning immediately and emit `ERR_LEXICAL` with 1-based line and column numbers.
- **Maximal-Munch Operators & Comments:** Two-character operators (`==`, `!=`, `<=`, `>=`, `&&`, `||`) take precedence over single-character tokens (`=`, `!`, `<`, `>`), standalone `&` or `|` characters are rejected with `ERR_LEXICAL`, and `//` single-line comments plus whitespace are skipped cleanly.

### 3.3 Lexical Verification (`tests/lexical/test_lexer_suite.c`)

The standalone C11 lexical unit suite verifies **53 / 53** assertions under `-std=c11 -Wall -Wextra -Wpedantic -Werror` and AddressSanitizer / UndefinedBehaviorSanitizer:

- Valid keyword, case-sensitive identifier, integer/float literal, string escape, comment, and adjacent-operator tokenization.
- 1-based line and column accuracy across multi-line LF/CRLF inputs.
- Negative boundary coverage: missing files, empty input, unrecognized characters (`@`), standalone `&`/`|`, malformed decimals (`3.`), unterminated strings, invalid escape sequences, and oversized source inputs (`> 1 MiB`).

---

## 4. Parser, AST Design & Error Recovery (Student 2 — Shugyla)

### 4.1 AST Representation & Ownership

- Tagged-union `ASTNode` (`ASTNodeType`: `AST_PROGRAM`, `AST_BLOCK`, `AST_LET_DECL`, `AST_ASSIGN`, `AST_PRINT_STMT`, `AST_IF_STMT`, `AST_WHILE_STMT`, `AST_UNARY_EXPR`, `AST_BINARY_EXPR`, `AST_NUMBER_EXPR`, `AST_VAR_EXPR`) carrying 1-based `line` and `col` metadata.
- Read-only AST traversal during execution (`const ASTNode *`).
- Explicit allocation and recursive cleanup via `ast_free(ASTNode *node)` on both success and error paths, preventing partial-tree leaks.

### 4.2 Recursive-Descent Grammar & Precedence

Aligned with `docs/LANGUAGE_GUIDE.md`, `parse_tokens(TokenList *)` implements recursive-descent parsing across eight precedence levels with left-to-right binary associativity:

```text
program    := statement* EOF
statement  := block | let_decl | assign_stmt | print_stmt | if_stmt | while_stmt
block      := "{" statement* "}"
let_decl   := "let" IDENT "=" expression ";"
assign     := IDENT "=" expression ";"
print_stmt := "print" "(" (STRING | expression) ("," (STRING | expression))* ")" ";"
if_stmt    := "if" "(" expression ")" block ("else" block)?
while_stmt := "while" "(" expression ")" block
```

Expression precedence from tightest to loosest:

1. **Primary:** `NUMBER`, `IDENTIFIER`, `(` `expression` `)`
2. **Unary (right-recursive):** `+`, `-`, `!`
3. **Factor (left-associative):** `*`, `/`
4. **Term (left-associative):** `+`, `-`
5. **Comparison (left-associative):** `<`, `<=`, `>`, `>=`
6. **Equality (left-associative):** `==`, `!=`
7. **Logical AND (left-associative):** `&&`
8. **Logical OR (left-associative):** `||`

Nested blocks and parenthesized/unary expressions are guarded by `MINILANG_MAX_NESTING_DEPTH` (`128`) to prevent stack overflow on pathological inputs.

### 4.3 Mid-Expression Syntax Error Handling & Demos

- Parser reports syntax and nesting-depth errors and frees partially constructed AST nodes on early exit.
- Verified with AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) with zero memory leaks or crashes.
- Covered by `tests/syntax/test_parser_suite.c` (**6 / 6**) and all 8 verified `examples/*.ml` demonstration programs listed in `examples/README.md`.

### 4.4 End-to-End Pipeline Trace (`examples/factorial.ml`)

Running `./bin/minilang --ast examples/factorial.ml` produces the indented tree below prior to execution, and `./bin/minilang examples/factorial.ml` evaluates it to `Factorial: 120`:

```text
Program (2:1)
  LetDecl name="n" (2:1)
    NumberLiteral 5 (2:9)
  LetDecl name="result" (3:1)
    NumberLiteral 1 (3:14)
  WhileStmt (4:1)
    Condition:
      BinaryExpr op=">" (4:10)
        VarExpr name="n" (4:8)
        NumberLiteral 1 (4:12)
    Body:
      Block (4:15)
        Assign name="result" (5:5)
          BinaryExpr op="*" (5:21)
            VarExpr name="result" (5:14)
            VarExpr name="n" (5:23)
        Assign name="n" (6:5)
          BinaryExpr op="-" (6:11)
            VarExpr name="n" (6:9)
            NumberLiteral 1 (6:13)
  PrintStmt (8:1)
    StringLiteral "Factorial:" (8:7)
    VarExpr name="result" (8:21)
```

---

## 5. Runtime Environment, Error Reporting & CLI Integration (Student 3 — Maksym)

### 5.1 Lexical Scope Stack (`src/environment.c`)

`Environment` maintains a singly linked stack of `Scope` frames (`Scope *current`), where each `Scope` holds a linked list of heap-allocated `Variable` bindings (`name`, `double value`, `next`) and a `parent` pointer:

- `env_init` creates the root global scope (`parent == NULL`); `env_free` releases every remaining scope frame and duplicated variable name.
- `env_push_scope` and `env_pop_scope` manage block lifetimes, with `env_pop_scope` guarding against popping the global root scope (`parent == NULL`).
- `env_define` checks only `env->current` for duplicate declarations (rejecting same-scope redeclaration while permitting outer-scope shadowing). `env_get` and `env_assign` traverse from `env->current` outward through `parent` pointers to read or update the nearest enclosing binding.

### 5.2 AST Execution & Safety Guards (`src/interpreter.c`)

`interpreter_execute` walks `const ASTNode *` without mutating the AST and enforces runtime safety:

- **Short-Circuit Logical Operators:** `&&` returns `0` immediately when the left operand is `0.0`, and `||` returns `1` immediately when the left operand is non-zero, skipping right-hand evaluation (e.g., `x != 0 && 10 / x > 2` safely avoids division by zero).
- **Declaration & Scoping Semantics:** `AST_LET_DECL` evaluates its initializer expression before calling `env_define`, allowing shadowed initializers such as `let x = x + 1;` to read the enclosing `x`. `AST_BLOCK` pushes a scope on entry and unconditionally calls `env_pop_scope` on exit—including when an inner statement fails—so `while` loop iterations re-execute the AST body with a fresh block scope each iteration.
- **Numeric & Resource Guards:** Division by zero (`right == 0.0`) and non-finite arithmetic results (`!isfinite(res)`) report `ERR_RUNTIME` at the AST node's `line` and `col`; `-0.0` is normalized to `0.0`; `print(...)` evaluates all expression arguments before writing space-separated `%.15g` values and trailing `\n` so errors never emit partial lines.
- **Step Budget (`--max-steps`):** `charge_step` charges 1 step when each statement begins and 1 step on every `while` condition check, halting infinite loops cleanly with `ERR_RESOURCE_LIMIT` and nonzero exit status.

### 5.3 Uniform Error Reporter & CLI Pipeline (`src/error.c`, `src/main.c`)

- `error.c` formats all `MiniError` categories (`ERR_FILE`, `ERR_LEXICAL`, `ERR_SYNTAX`, `ERR_RUNTIME`, `ERR_RESOURCE_LIMIT`) as `<file>:<line>:<col>: <Category>: <message>` (omitting `:line:col` when `line == 0`) and borrows `SourceBuffer` via `source_get_line_text` to print a tab-aligned `^` caret snippet:

```text
tests/errors/err_div_zero.ml:2:14: Runtime error: division by zero
  let res = 10 / denom;
               ^
```

- `main.c` parses `--tokens`, `--ast`, `--check`, `--max-steps <N>` (default `1000000`, positive integer validated), and `--help`, validates CLI errors through `error_print`, and enforces `env_free`, `ast_free`, `token_list_free`, and `source_free` via a single `cleanup:` exit path.

---

## 6. Verification & Test Suite

### 6.1 Summary Test Matrix

`make test` and `make test-asan` build `bin/minilang` and run all three C unit suites plus the automated CLI runner (`tests/run_runtime_tests.py`) under `-std=c11 -Wall -Wextra -Wpedantic -Werror`:

| Suite / Case | Coverage | Target / Mode | Result |
| :--- | :--- | :--- | :--- |
| `test_lexer_suite.c` | Keywords, numbers, escapes, boundary & file/lex errors | `make test` & `test-asan` | Passed (`53/53`) |
| `test_parser_suite.c` | Precedence, unary ops, blocks, mid-expr syntax errors | `make test` & `test-asan` | Passed (`6/6`) |
| `test_runtime_suite.c` | `Environment` scoping, `error_print`, short-circuit, limits | `make test` & `test-asan` | Passed (`41/41`) |
| `tests/execution/*.ml` | 11 valid programs vs `.expected` outputs | `run_runtime_tests.py` | Passed (`11/11`) |
| `tests/errors/*.ml` | 19 error, empty-file, early-print suppression & limit cases | `run_runtime_tests.py` | Passed (`19/19`) |
| CLI Flag Checks | `--help`, bad/missing flags, `--max-steps 0`, `--tokens`/`--ast`/`--check` | `run_runtime_tests.py` | Passed (`10/10`) |
| `examples/*.ml` | All 8 demo programs vs `examples/README.md` outputs | `run_runtime_tests.py` | Passed (`8/8`) |

### 6.2 Clean-Clone README Verification

- Cloned cleanly into `/tmp/minilang-clean-check` from GitHub.
- Built and tested via `make clean && make test && make test-asan` with zero warnings, zero errors under `-Werror`, zero ASan/UBSan leaks, and **48/48** passing automated CLI checks.
- Verified sample runs: `./bin/minilang examples/calculator.ml` (`Result: 33`) and `./bin/minilang examples/factorial.ml` (`Factorial: 120`).

---

## 7. Experimental Evaluation

### 7.1 Experiment A — Lexer & Pipeline Scaling (Student 1 — Gizem)

To isolate frontend and straight-line pipeline throughput from loop iteration overhead, `experiments/scripts/gen_exp_a.py` generates synthetic MiniLang programs containing $N \in \{100, 1{,}000, 10{,}000\}$ sequential assignment statements (`let x = 0; x = x + 1; ... print(x);`), and `experiments/scripts/bench_exp_a.c` records wall-clock stage latencies across **7 independent trials per input size** excluding file I/O and diagnostic printing (`experiments/data/exp_a_results.csv`, aggregated in `experiments/exp_a_raw.csv`).

| Assignments ($N$) | Tokens | AST Nodes | Lexer Mean (ms) | Parser Mean (ms) | Execution Mean (ms) | Total Mean (ms) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **100** | 611 | 405 | 0.0487 | 0.0264 | 0.0081 | 0.0831 |
| **1,000** | 6,011 | 4,005 | 0.3309 | 0.2058 | 0.0248 | 0.5615 |
| **10,000** | 60,011 | 40,005 | 3.0155 | 2.1906 | 0.2192 | 5.4253 |

**Key Findings:**

1. **Linear $O(N)$ Scaling:** Increasing source size by $100\times$ (from 100 to 10,000 statements; 611 to 60,011 tokens) scales total pipeline latency by $65.3\times$ (`0.0831 ms` to `5.4253 ms`), confirming linear time complexity with amortized $O(1)$ `TokenList` growth.
2. **Frontend Dominance on Straight-Line Programs:** Without loop overhead, lexical analysis accounts for **55.6%–58.9%** of total execution time and recursive-descent parsing accounts for **31.8%–40.4%**, while single-pass AST evaluation accounts for only **4.0%–9.7%**.

### 7.2 Experiment B — Loop Scaling & Comparison (Student 3 — Maksym)

To measure execution cost independently of source length, `experiments/run_exp_b.py` holds a 7-line `while`-loop program constant while scaling loop iterations $K \in \{1{,}000, 10{,}000, 100{,}000\}$ across **5 runs per workload** (`experiments/exp_b_raw.csv`, summarized in `experiments/exp_b_summary.txt`), and verifies exact step counts against the interpreter's `--max-steps` boundary:

| Loop Iterations ($K$) | Mean Time (ms) | Std Dev (ms) | Verified Execution Steps |
| :--- | :--- | :--- | :--- |
| **1,000** | 0.928995 | 0.034299 | 4,004 |
| **10,000** | 3.226856 | 0.120970 | 40,004 |
| **100,000** | 27.232542 | 4.166087 | 400,004 |

**Key Findings:**

1. **Iteration-Driven Execution Cost:** Increasing loop count by $100\times$ increases executed steps by $100\times$ (`4,004` to `400,004`) and raises wall-clock time from `0.929 ms` to `27.233 ms` ($29.3\times$ total including constant process startup and 7-line parse overhead), while lexing/parsing cost stays constant.
2. **Contrast with Experiment A:** Because MiniLang parses the loop body once into an immutable AST and re-executes the tree across iterations, source length governs lexer/parser time (Experiment A), whereas iteration count governs interpreter execution time (Experiment B).

![Experiment B Loop Scaling](../experiments/exp_b_loop_scaling.png)

![Experiment A vs Experiment B Comparison](../experiments/exp_a_vs_b_comparison.png)

---

## 8. Team Contribution Matrix

| Deliverable | Primary Contributor | Code Reviewer | Verified Evidence & Commits |
| :--- | :--- | :--- | :--- |
| Source Reader & Lexer (`source`, `token`, `lexer`) | Student 1 — Gizem | Student 2 — Shugyla | `test_lexer_suite.c` (`53/53`), `--tokens` outputs, `LANGUAGE_GUIDE.md` (commit `3c2b4c5`) |
| Parser & AST Engine (`ast`, `parser`, `examples/`) | Student 2 — Shugyla | Student 3 — Maksym | `test_parser_suite.c` (`6/6`), `--ast` outputs, 8 demos, `/tmp/minilang-clean-check` |
| Runtime, Environment, Error & CLI (`environment`, `interpreter`, `error`, `main.c`, `Makefile`) | Student 3 — Maksym | Student 1 — Gizem | `test_runtime_suite.c` (`41/41`), `run_runtime_tests.py` (`48/48`), **PR #11** (`feat/unified-make-test`) |
| Automated Test Suite & ASan/UBSan Integration | Joint Team | Cross-review | `make clean && make test && make test-asan` (`0` leaks/warnings, approved in **PR #11**) |
| Performance Experiments (Exp A & Exp B) | Student 1 — Gizem (Exp A), Student 3 — Maksym (Exp B) | Student 2 — Shugyla | `exp_a_results.csv`, `exp_b_raw.csv`, `exp_b_summary.txt`, 2 charts |
| Technical Report, Language Guide & Final Docs | Student 2 — Shugyla (Report lead), Student 1 — Gizem (`LANGUAGE_GUIDE.md`), Joint | All Members | `docs/TECHNICAL_REPORT.md`, `docs/LANGUAGE_GUIDE.md`, `docs/AI_USE_STATEMENT.md` |

---

## 9. Limitations, Lessons Learned & Conclusion

- **Parser Diagnostic Path:** `src/parser.c` prints syntax and nesting-depth errors directly to `stderr` rather than routing through `error_print` with source-line carets; unifying parser errors with `MiniError` is a straightforward future refinement.
- **Make Build-Mode Switching:** `Makefile` shares `build/` between normal and ASan targets (`asan` and `test-asan` invoke `clean` automatically, while switching from ASan back to `make test` requires `make clean` to avoid linking stale ASan `.o` files).
- **Conclusion:** Decoupling the nine C11 modules behind explicit header ownership contracts, strict compiler flags (`-Wall -Wextra -Wpedantic -Werror`), and continuous ASan/UBSan verification produced a leak-free, predictable MiniLang interpreter whose measured scaling closely matches theoretical $O(N)$ frontend and $O(K)$ loop execution complexity.

---

## 10. AI-Use Statement & Accountability

- **Tools Used:** Antigravity / Google Gemini and OpenAI ChatGPT / Codex (full log maintained in `docs/AI_USE_STATEMENT.md`).
- **Tasks Assisted:** Reviewing C11 edge cases in lexical scanning, recursive-descent AST cleanup, and `Makefile` sanitizer targets; generating negative boundary test fixtures; and structuring documentation and Python plotting scripts.
- **Concrete Examples Checked, Corrected, or Rejected:**
  - **Parser ↔ Token ABI Alignment (`include/parser.h`, `src/parser.c`):** Caught and replaced local `TOKEN_*` / `TokenList.tokens` stubs with `#include "token.h"` (`TOK_*`, `TokenList.items`, `number_val`, `size_t` line/column) so `lexer_tokenize` and `parse_tokens` share an identical layout.
  - **Keyword & Escape Audit (`src/lexer.c`, `docs/TECHNICAL_REPORT.md`):** Removed inaccurate draft claims of `true`/`false` keywords and `\r` escapes so documentation matches the 5 implemented keywords (`let`, `if`, `else`, `while`, `print`) and 4 escapes (`\n`, `\t`, `\"`, `\\`).
  - **Raw `strtod` Rejection (`src/lexer.c`):** Rejected calling `strtod` directly on raw source slices without pre-validation because `strtod` permits leading whitespace, hexadecimal floats, and `inf`/`nan`; enforced explicit digit/decimal validation before `strtod`.
  - **Overflow Test Compatibility (`tests/errors/err_non_finite_overflow.ml`):** Replaced scientific-notation literal `1e308` (unsupported by `scan_number`) with iterative squaring in a `while` loop to trigger `!isfinite(res)` cleanly at runtime.
  - **Real Benchmark & Sanitizer Verification:** Rejected placeholder numbers; all Experiment A (`experiments/data/exp_a_results.csv`) and Experiment B (`experiments/exp_b_raw.csv`) results were measured directly, and all code was verified via `make clean && make test && make test-asan` (`53/53` lexer, `6/6` parser, `41/41` runtime unit assertions, and `48/48` CLI checks with zero leaks or warnings).
