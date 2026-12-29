# AI-Use Statement & Accountability Log

**Course:** CS 3005 — MiniLang Interpreter in C  
**Team:** Student 1 — Gizem (Frontend & Lexer), Student 2 — Shugyla (Parser & AST), Student 3 — Maksym (Runtime, CLI & Integration)

Per the project's AI-Use Accountability policy, this document records the AI tools used during development, their purpose, and concrete examples of generated code or edge cases that were manually verified or corrected by team members before committing/merging.

---

## 1. Tools & Scope of Use
- **Assistants:** Google Gemini and Antigravity / LLM coding assistants (used as coding, refactoring, test-generation, and documentation aides).
- **Activities Assisted:**
  - Drafting boilerplate C11 module implementations and unit/CLI test cases aligned with team-owned `.h` contracts.
  - Reviewing cross-module interfaces, `-Wall -Wextra -Wpedantic -Werror` compliance, and memory-cleanup paths.
  - Structuring Markdown documentation, PR summaries, and technical report formatting.

---

## 2. Concrete Verified & Corrected Edge Cases

1. **Parser ↔ Token Interface Alignment (`include/parser.h`, `src/parser.c`):**
   - *Issue caught during integration:* `src/parser.c` initially used local `TOKEN_*` and `TokenList.tokens` definitions that differed from Student 1 — Gizem's `include/token.h` (`TOK_*`, `TokenList.items`, `number_val`, `size_t` line/column).
   - *Verification & fix:* Replaced the local definitions with `#include "token.h"` and updated all token field accesses so `lexer_tokenize` and `parse_tokens` share an identical ABI.
2. **Circular Header Dependency (`include/source.h`, `include/error.h`):**
   - *Issue caught during compilation review:* `include/source.h` includes `error.h` before defining `SourceBuffer`, while `error_print` takes `const struct SourceBuffer *`.
   - *Verification & fix:* Added the `struct SourceBuffer` tag in `include/source.h` and forward-declared `struct SourceBuffer;` in `include/error.h`.
3. **Overflow Test Input Compatibility with Lexer (`tests/errors/err_non_finite_overflow.ml`):**
   - *Issue caught before test execution:* MiniLang's `scan_number` in `src/lexer.c` does not accept scientific notation (`1e308`).
   - *Verification & fix:* Rewrote the overflow test to repeatedly square a finite integer literal in a `while` loop so it lexes validly and triggers `!isfinite(res)` at runtime (`ERR_RUNTIME`).
4. **Technical Report Accuracy Audit (`docs/TECHNICAL_REPORT.md`):**
   - *Issue caught during final review:* Draft Section 3 contained broken escape characters (`\t` / `\f` rendered literally as tabs/form-feeds) and mismatched symbol names (`source_from_file`, `MINI_ERR_*`, `TokenArray`, `true`/`false` keywords) that did not match `src/source.c`, `src/lexer.c`, and `include/token.h`.
   - *Verification & fix:* Cross-checked every function name, enum, keyword list, escape sequence, and benchmark value directly against the C source files and raw CSV/summary outputs (`exp_a_results.csv`, `exp_b_summary.txt`).
5. **End-to-End Clean-Clone Build & Sanitizer Verification:**
   - All merged code was independently compiled and executed by teammates via `make clean && make test && make test-asan` (`48/48` automated CLI checks, `53/53` lexical assertions, `6/6` parser assertions, `test_runtime_suite`, zero compiler warnings, and zero ASan/UBSan leaks).

---

## 3. Team Member Sign-Off
- **Student 1 — Gizem:** Used Google Gemini to review C11 lexical edge cases, brainstorm boundary tests, and proofread `docs/LANGUAGE_GUIDE.md` and Technical Report §3 & §7.1; manually verified and corrected `src/source.c`, `src/token.c`, `src/lexer.c` (rejecting raw `strtod` without manual pre-validation for leading whitespace/hex floats), `tests/lexical/test_lexer_suite.c` (`53/53`), and Experiment A (`bench_exp_a.c`).
- **Student 2 — Shugyla:** Used Antigravity / LLM coding assistants to draft recursive-descent parser structure and syntax test cases; manually verified and corrected `src/ast.c`, `src/parser.c` (aligning token enums and `TokenList.items` ABI with `include/token.h`, and ensuring partial AST cleanup on syntax/nesting-depth errors), `tests/syntax/test_parser_suite.c` (`6/6`), `examples/*.ml` (8 demos), and clean-clone ASan/UBSan verification.
- **Student 3 — Maksym:** Used Antigravity / LLM coding assistants to structure runtime execution, CLI test runners, and benchmark plotting scripts; manually verified and corrected `src/error.c` and `include/source.h` (resolving the `struct SourceBuffer` forward-declaration circularity), `src/environment.c`, `src/interpreter.c` (updating `err_non_finite_overflow.ml` to trigger runtime `!isfinite` via repeated squaring rather than unsupported `1e308` literals), `src/main.c`, `Makefile`, `tests/run_runtime_tests.py` (`48/48`), and Experiment B (`run_exp_b.py`, `plot_charts.py`).
