# Automated Test Suite

| Subdirectory / File | Owner | Coverage | Focus |
| :--- | :--- | :--- | :--- |
| `tests/lexical/` | Student 1 | `test_lexer_suite.c` + 8 `.ml` fixtures | Keywords vs. identifiers, numbers, 2-char operators, `//` comments, string escapes, error cases |
| `tests/syntax/` | Student 2 | `test_parser_suite.c` + 4 `.ml` fixtures | Operator precedence/associativity, parentheses, unary ops, `if`/`else`, nested blocks, mid-expression errors |
| `tests/execution/` | Student 3 | `test_runtime_suite.c` + 11 `.ml`/`.expected` pairs | Factorial, Fibonacci, sum/avg, nested loops, 0-iteration loop, block shadowing, outer assignment, short-circuit `&&`/`\|\|`, numeric formatting |
| `tests/errors/` | Student 3 / Joint | 19 `.ml` cases | Empty file, invalid char, unterminated string, bad escape, missing semicolon, unmatched brace, early print before syntax error, undeclared/block-scoped/duplicate variables, division by zero, non-finite overflow, `--max-steps`, excessive nesting |

## Running All Tests

```bash
# Run all 3 C unit suites (lexer, parser, runtime) + automated CLI runner (48 checks)
make test

# Run the entire suite with AddressSanitizer & UndefinedBehaviorSanitizer
make test-asan

# Run only the Python CLI runner directly against a built binary
python3 tests/run_runtime_tests.py --bin ./bin/minilang
```
