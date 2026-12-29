# MiniLang Interpreter in C11 — Technical Report

**Course:** CS 3005  
**Date:** December 2026  
**Team Members & Roles:**
- **Student 1 — Gizem (Frontend & Lexer Lead):** Source buffer, tokenization, boundary hardening, `test_lexer_suite.c`, Experiment A (`gen_exp_a.py`, `bench_exp_a.c`), `LANGUAGE_GUIDE.md`
- **Student 2 — Shugyla (Parser & AST Lead):** AST representation, recursive-descent parser, syntax/error tests, 8 demonstration programs (`examples/`), clean-clone README verification, Technical Report lead
- **Student 3 — Maksym (Runtime, CLI & Integration Lead):** Error reporting, lexical environment, AST interpreter, CLI pipeline (`main.c`), `Makefile` build/test automation, execution/resource tests, Experiment B (`run_exp_b.py`, `plot_charts.py`)

---

## 1. Abstract
MiniLang is a compact imperative programming language implemented from scratch in ISO C11 without external parser generators or expression-evaluation libraries. The interpreter processes `.ml` source files through a four-stage pipeline—file loading (`source`), lexical scanning (`lexer`), recursive-descent parsing into a tagged-union abstract syntax tree (`parser`/`ast`), and tree-walking execution over a linked lexical-scope stack (`environment`/`interpreter`)—with uniform `file:line:col` source-caret diagnostics (`error`) and explicit memory-ownership contracts across all nine modules. All code compiles cleanly under `-std=c11 -Wall -Wextra -Wpedantic -Werror` and passes AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) checks with zero memory leaks. Automated verification covers 53 lexical assertions, 6 parser assertions, and 48 CLI/runtime/error checks across valid execution, short-circuit `&&`/`||`, block shadowing, division-by-zero and non-finite checks, `--max-steps` loop termination, and syntax-error suppression before execution. Experimental benchmarks demonstrate $O(N)$ scaling with source size in straight-line programs (Experiment A: 55.6%–58.9% lexer, 31.8%–40.4% parser, 4.0%–9.7% execution) versus execution-dominated scaling in loop-intensive workloads (Experiment B: 4,004 to 400,004 steps across 1,000–100,000 iterations at constant source size).

---

## 2. System Architecture & Pipeline
MiniLang follows a strictly decoupled four-stage pipeline orchestrated by `src/main.c`:

```text
.ml file -> [source_load_file] -> SourceBuffer -> [lexer_tokenize] -> TokenList
         -> [parse_tokens] -> ASTNode* -> [interpreter_execute] -> stdout / exit code
