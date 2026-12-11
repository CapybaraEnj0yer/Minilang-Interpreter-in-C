# CS3005 MiniLang Interpreter in C

A from-scratch C11 command-line interpreter for **MiniLang**, built by a 3-student team without external parser generators or expression evaluation libraries.

## Repository Layout

```text
minilang/
├── Makefile                 # C11 build (-Wall -Wextra -Wpedantic) & ASan target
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
├── tests/                   # 30+ automated test cases organized by pipeline stage
│   ├── lexical/             # Student 1 (5+ cases)
│   ├── syntax/              # Student 2 (5+ cases)
│   ├── execution/           # Student 3 (10+ cases)
│   └── errors/              # Student 3 / Joint (10+ cases)
├── examples/                # Student 2: 8 required demonstration .ml programs
├── experiments/             # Performance benchmarking scripts & CSV data
│   ├── scripts/             # Student 1 (Exp A generator) & Student 3 (Exp B runner)
│   └── data/                # Raw trial timing CSVs (ignored by git)
└── docs/                    # Language Guide, Technical Report, AI-Use Statement
```

## Team Ownership & Peer Review

| Student | Role | Owned Modules | Reviewer |
| :--- | :--- | :--- | :--- |
| **Student 1** | Frontend & Lexer Lead | `source`, `token`, `lexer`, `tests/lexical/`, Exp A generator | Student 2 |
| **Student 2** | Parser & AST Lead | `ast`, `parser`, `tests/syntax/`, `examples/` (8 demo programs) | Student 3 |
| **Student 3** | Runtime, CLI & Integration Lead | `environment`, `interpreter`, `error`, `main.c`, `tests/execution/`, `tests/errors/`, Exp B harness | Student 1 |

## Building & Running

```bash
# Standard strict C11 build
make

# Build with AddressSanitizer & UndefinedBehaviorSanitizer
make asan

# Clean build artifacts
make clean
```

### Planned CLI Modes

- `./bin/minilang program.ml` — Tokenize, parse complete AST, and execute.
- `./bin/minilang --tokens program.ml` — Print token table (Line, Column, Type, Value).
- `./bin/minilang --ast program.ml` — Print indented AST without executing.
- `./bin/minilang --check program.ml` — Validate lexical and syntactic correctness only.
- `./bin/minilang --max-steps N program.ml` — Override execution-step budget.
- `./bin/minilang --help` — Display CLI usage.

## Git Workflow

1. Keep `main` compiling cleanly at all times (`-Wall -Wextra -Wpedantic -Werror`).
2. Work on feature branches named after your module (e.g., `feat/lexer-scanner`, `feat/parser-expr`, `feat/env-scopes`).
3. Open a Pull Request and get approval from your assigned peer reviewer before merging to `main`.
