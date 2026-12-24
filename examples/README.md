# Demonstration Programs

The 8 MiniLang demonstration programs in this directory verify end-to-end execution across arithmetic, conditionals, loops, lexical scoping, and short-circuit logic:

| File | Feature Demonstrated | Verified Output |
| :--- | :--- | :--- |
| `calculator.ml` | Precedence, parentheses, unary `-` | `Result: 33` |
| `factorial.ml` | Variables, multiplication, `while` loop (`5!`) | `Factorial: 120` |
| `fibonacci.ml` | Loop-local `let` redeclaration across 8 iterations | `Fib: 0` through `Fib: 13` (8 lines) |
| `grade_classifier.ml` | Comparisons (`>=`) and nested `if`/`else` | `Grade: B` |
| `nested_loops.ml` | Nested `while` loops and inner scope variables | `Star 1` / `Star 1`, `Star 2` / `Star 1`, `Star 2`, `Star 3` |
| `scope_demo.ml` | Block shadowing and outer-variable reassignment | `Outer x: 10`, `Inner shadowed x: 20`, `Updated outer x: 15` |
| `short_circuit.ml` | Short-circuit `&&` avoiding `10 / x` when `x == 0` | `Division avoided` |
| `sum_avg.ml` | Arithmetic expressions and division | `Sum: 100`, `Average: 25` |

Run any example with:

```bash
./bin/minilang examples/factorial.ml
```
