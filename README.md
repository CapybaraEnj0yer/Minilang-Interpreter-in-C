# CS3005 MiniLang Interpreter in C

A from-scratch C11 command-line interpreter for **MiniLang**, built by a 3-student team without external parser generators or expression evaluation libraries.

## Repository Layout

```text
minilang/
├── Makefile                 # C11 build (-Wall -Wextra -Wpedantic -Werror), ASan, & unified test target
├── .gitignore
├── README.md
├── include/                 # Public module interfaces & ownership contracts
│   ├── source.h             # Student 1: File I/O, max-size check, line/col lookup
│   ├── token.h              # Student 1: TokenType, Token, TokenList, --tokens printer
│   ├── lexer.h              # Student 1: Lexical scanner
│   ├── ast.h                # Student 2: ASTNode structs, ast_free(), --ast printer
│   ├── parser.h             # Student 2: Recursive-descent parser & depth guard
│   ├── environment.h        # Student 3: Scoped symbol tables & shadowing
│   ├── interpreter.h        # Student 3: AST evaluator, short-circuit logic, --max-steps
│   └── error.h              # Student 3 (Shared): Uniform file:line:col error formatting
├── src/                     # Module implementations (1-to-1 with include/ + main.c)
│   ├── main.c               # Student 3: CLI flag parsing & pipeline orchestration
│   ├── source.c             # Student 1
│   ├── token.c              # Student 1
│   ├── lexer.c              # Student 1
│   ├── ast.c                # Student 2
│   ├── parser.c             # Student 2
│   ├── environment.c        # Student 3
│   ├── interpreter.c        # Student 3
│   └── error.c              # Student 3 (Shared)
├── tests/                   # Automated C suites & 48 CLI execution/error/example checks
│   ├── lexical/             # Student 1: test_lexer_suite.c + lexical .ml fixtures
│   ├── syntax/              # Student 2: test_parser_suite.c + syntax .ml fixtures
│   ├── execution/           # Student 3: test_runtime_suite.c + 11 .ml/.expected pairs
│   ├── errors/              # Student 3 / Joint: 19 error, empty-file, & limit .ml cases
│   └── run_runtime_tests.py # Automated CLI test runner
├── examples/                # Student 2: 8 demonstration .ml programs + verified outputs
├── experiments/             # Performance benchmarking scripts, CSV data, & comparison charts
│   ├── scripts/             # Student 1 (gen_exp_a.py, bench_exp_a.c)
│   ├── data/                # Experiment A detailed CSV (exp_a_results.csv)
│   ├── run_exp_b.py         # Student 3: Experiment B loop-scaling benchmark
│   └── plot_charts.py       # Student 3: Experiment A & B comparison chart generator
└── docs/                    # Language Guide, Technical Report, & recorded test logs
```

## Team Ownership & Peer Review

| Student | Role | Owned Modules | Reviewer |
| :--- | :--- | :--- | :--- |
| **Student 1** | Frontend & Lexer Lead | `source`, `token`, `lexer`, `tests/lexical/`, Exp A | Student 2 |
| **Student 2** | Parser & AST Lead | `ast`, `parser`, `tests/syntax/`, `examples/` (8 demo programs), Technical Report | Student 3 |
| **Student 3** | Runtime, CLI & Integration Lead | `environment`, `interpreter`, `error`, `main.c`, `tests/execution/`, `tests/errors/`, Exp B | Student 1 |

## Building & Running

```bash
# Standard strict C11 build (-std=c11 -Wall -Wextra -Wpedantic -Werror)
make

# Build with AddressSanitizer & UndefinedBehaviorSanitizer
make asan

# Run all 3 C unit suites + automated CLI runner (48 checks)
make test

# Run the full test suite under ASan & UBSan
make test-asan

# Clean build artifacts
make clean
```

### CLI Modes

- `./bin/minilang <program.ml>` — Tokenize, parse complete AST, and execute.
- `./bin/minilang --tokens <program.ml>` — Print token table (Line, Column, Type, Value).
- `./bin/minilang --ast <program.ml>` — Print indented AST without executing.
- `./bin/minilang --check <program.ml>` — Validate lexical and syntactic correctness only.
- `./bin/minilang --max-steps <N> <program.ml>` — Override execution-step budget (default: `1000000`).
- `./bin/minilang --help` — Display CLI usage and exit `0`.

### Running Individual Test Suites

```bash
# Lexical unit suite (Student 1)
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude \
    tests/lexical/test_lexer_suite.c build/source.o build/token.o build/lexer.o build/error.o \
    -o bin/test_lexer_suite -lm && ./bin/test_lexer_suite

# Parser unit suite (Student 2)
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude \
    tests/syntax/test_parser_suite.c build/source.o build/token.o build/lexer.o build/ast.o build/parser.o build/error.o \
    -o bin/test_parser_suite -lm && ./bin/test_parser_suite

# Runtime/environment/error C suite + CLI test runner (Student 3)
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude \
    tests/execution/test_runtime_suite.c build/source.o build/token.o build/lexer.o build/ast.o build/parser.o build/environment.o build/interpreter.o build/error.o \
    -o bin/test_runtime_suite -lm && ./bin/test_runtime_suite
python3 tests/run_runtime_tests.py --bin ./bin/minilang
```

### Performance Experiments

```bash
# Experiment A: generate 100 / 1,000 / 10,000 assignment programs & benchmark phases
python3 experiments/scripts/gen_exp_a.py
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude \
    experiments/scripts/bench_exp_a.c build/source.o build/token.o build/lexer.o build/ast.o build/parser.o build/environment.o build/interpreter.o build/error.o \
    -o bin/bench_exp_a -lm && ./bin/bench_exp_a

# Experiment B: loop workload scaling (1,000 / 10,000 / 100,000 iterations) & charts
python3 experiments/run_exp_b.py --bin ./bin/minilang
python3 experiments/plot_charts.py
```

## Git Workflow

1. Keep `main` compiling cleanly at all times (`-Wall -Wextra -Wpedantic -Werror`).
2. Work on feature branches named after your module (e.g., `feat/lexer-scanner`, `feat/parser-expr`, `feat/runtime-tests`).
3. Open a Pull Request and get approval from your assigned peer reviewer before merging to `main`.
