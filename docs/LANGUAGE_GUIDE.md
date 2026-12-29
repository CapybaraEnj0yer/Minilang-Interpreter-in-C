# MiniLang Language Guide

## 1. Source Files & Encoding
- **File Extension:** `.ml` (UTF-8 / ASCII text).
- **Maximum File Size:** `1,048,576` bytes (`1 MiB`). Files exceeding this limit are rejected with a `File error` before scanning begins.
- **Empty Files:** A `0`-byte file (or a file containing only whitespace and comments) is valid and produces no output.

## 2. Comments & Whitespace
- **Whitespace:** Spaces (`' '`), horizontal tabs (`'\t'`), carriage returns (`'\r'`), and newlines (`'\n'`) separate tokens and are otherwise ignored. Whitespace never merges adjacent tokens (`12 34` scans as two separate `NUMBER` tokens).
- **Single-Line Comments:** Begin with `//` and extend to the next `\n` or `EOF`. Comment markers placed inside double-quoted string literals (`"a // b"`) are preserved as literal text.

## 3. Identifiers & Reserved Keywords
- **Case Sensitivity:** MiniLang is strictly case-sensitive (`score` and `Score` are distinct identifiers).
- **Identifier Rule:** Must start with an ASCII letter (`a`–`z`, `A`–`Z`) or underscore (`_`), followed by zero or more ASCII letters, digits (`0`–`9`), or underscores.
- **Reserved Keywords:**
  - `let`
  - `if`
  - `else`
  - `while`
  - `print`

## 4. Numeric Literals & Floating-Point Representation
- **Representation:** All numbers are stored internally as IEEE-754 double-precision floating-point values (`double` in C).
- **Valid Formats:** One or more ASCII digits (`0`–`9`), optionally followed by a decimal point `.` and one or more digits (e.g., `0`, `42`, `3.14`, `0.5`).
- **Invalid Formats:**
  - Leading or trailing decimal points without digits (`.5`, `3.`)
  - Identifiers immediately following digits (`2value`)
  - Values overflowing finite `double` bounds (`ERANGE` / non-finite values)
- **Floating-Point Precision Note:** Because numbers are represented in binary IEEE-754 `double` format, decimal fractions such as `0.1 + 0.2` may experience standard binary rounding inaccuracies (`0.30000000000000004`), which can affect `==` equality comparisons.

## 5. String Literals & Escape Sequences
- Strings are enclosed in double quotes (`"..."`) and are valid as arguments inside `print(...)`.
- **Supported Escape Sequences:**
  - `\n` — Newline
  - `\t` — Horizontal tab
  - `\"` — Double quotation mark
  - `\\` — Backslash
- Unterminated strings (hitting a raw newline or `EOF` before closing `"`) and unsupported escape sequences (such as `\q` or `\a`) trigger an immediate `Lexical error`.

## 6. Operators & Punctuation
| Category | Tokens |
| :--- | :--- |
| **Arithmetic** | `+`, `-`, `*`, `/` |
| **Assignment** | `=` |
| **Comparison** | `<`, `<=`, `>`, `>=`, `==`, `!=` |
| **Logical** | `&&`, `\|\|`, `!` |
| **Delimiters** | `(`, `)`, `{`, `}`, `,`, `;` |

Two-character operators (`<=`, `>=`, `==`, `!=`, `&&`, `\|\|`) use maximal-munch scanning so adjacent symbols without whitespace (e.g., `a<=10&&b!=0`) scan into their exact multi-character tokens. Standalone `&` and `|` characters are not valid operators and trigger a `Lexical error`.

## 7. File & Lexical Error Format
Lexical diagnostics use 1-based line and column numbers. When source text is available, a caret (`^`) marks the error location. File errors may lack source text, and parser diagnostics use a separate format.

```text
<filename>:<line>:<column>: <Category>: <detail>
  <source line>
  ^
```

- **`File error`:** Missing or unreadable input path, directory path instead of a regular file, or file size exceeding `1,048,576` bytes (`1 MiB`).
- **`Lexical error`:** Unrecognized character (e.g., `@`, standalone `&` or `|`), malformed numeric literal (e.g., `3.`, `.5`, `2value`), numeric overflow (`ERANGE`), unterminated string literal, or unsupported escape sequence.

## 8. Variable declarations and assignment

Use `let name = expression;` to create a numeric variable. An initializer is required. Use `name = expression;` to update an existing variable. Both statements end in a semicolon.

```ml
let points = 10;
points = points + 5;
print(points);
```

This prints `15`. The right side reads the previous value before the assignment takes effect. Use `==` to compare values. Assignment cannot appear inside an expression.

## 9. Expressions and operator precedence

The table runs from highest to lowest precedence. Parentheses override this order. For example, `2 + 3 * 4` evaluates to `14`, while `(2 + 3) * 4` evaluates to `20`.

| Operators | Meaning |
| --- | --- |
| Unary `+`, `-`, `!` | Identity, negation, logical NOT |
| `*`, `/` | Multiplication and division |
| `+`, `-` | Addition and subtraction |
| `<`, `<=`, `>`, `>=` | Ordering |
| `==`, `!=` | Equality and inequality |
| `&&` | Logical AND |
| `\|\|` | Logical OR |

Binary operators on the same row group from left to right. For example, `12 / 3 * 2` gives `8`. Unary operators group from right to left.

Zero is false and every nonzero number is true. Comparisons and logical operations return `1` or `0`. Logical operators short-circuit. In `x != 0 && 10 / x > 2`, a zero value of `x` makes the left side false, so the division is skipped. Likewise, `||` skips its right side when the left side is true.

## 10. Print statements

`print(...);` takes one or more comma-separated string literals or numeric expressions. It inserts one space between arguments and ends the line with a newline. Numbers use up to 15 significant digits and may appear in scientific notation.

```ml
print("Total:", 2 + 3, "Average:", 5 / 2);
```

Output

```text
Total: 5 Average: 2.5
```

## 11. Conditional statements

Enclose the condition in parentheses and each branch in braces. Only the selected branch runs. The optional `else` block runs when the condition is zero. To test another condition there, nest an `if` inside that block.

```ml
let score = 72;
if (score >= 60) {
    print("Pass");
} else {
    print("Fail");
}
```

This prints `Pass`. No semicolon follows a closing block brace.

## 12. While loops

`while (condition) { ... }` tests the condition before each iteration. If the first test is false, the body never runs. Each iteration creates a fresh block scope. Update a variable declared outside the loop to carry a value into the next iteration.

```ml
let n = 3;
while (n > 0) {
    let square = n * n;
    print(square);
    n = n - 1;
}
```

This prints `9`, `4` and `1` on separate lines. After the loop, `n` is zero and `square` is out of scope.

## 13. Block scope, shadowing and variable lifetime

A pair of braces introduces a scope, even outside a conditional or loop. Reading or assigning a name uses the nearest visible declaration. A second `let` for the same name in one scope raises a runtime error.

An inner declaration can **shadow** an outer variable. The inner variable disappears when its block ends. An assignment without an inner declaration updates the outer variable, and the change persists after the block. The second program in §15 demonstrates both cases.

## 14. Runtime errors and execution limits

The interpreter parses the entire file before running any statements. Use `./bin/minilang --check program.ml` to check lexical rules and syntax. This command does not execute the program, so it cannot detect errors such as division by zero.

Execution stops with a nonzero exit status on the first runtime error. Earlier output remains visible. Common causes include reading or assigning an undeclared variable, redeclaring a variable in the same scope, dividing by zero and producing a non-finite arithmetic result.

| Limit | Behavior |
| --- | --- |
| Source size | Files larger than 1 MiB are rejected. |
| Parser nesting | The parser uses a nesting limit of 128 for nested constructs such as blocks, parentheses and unary expressions. |
| Execution steps | The default budget is 1,000,000 steps. Set a positive integer with `./bin/minilang --max-steps 5000 program.ml`. |

Statements, block entries and loop condition checks consume steps. A loop can therefore exhaust its budget in fewer iterations than the specified step count.

## 15. Complete example programs with outputs

### Factorial

Run `./bin/minilang examples/factorial.ml` from the project root after building.

```ml
let n = 5;
let result = 1;
while (n > 1) {
    result = result * n;
    n = n - 1;
}
print("Factorial:", result);
```

Output

```text
Factorial: 120
```

### Shadowing and reassignment

Run `./bin/minilang examples/scope_demo.ml`. The first block declares a local `x`. The second block updates the original `x`, which still holds `10` when that block begins.

```ml
let x = 10;
print("Outer x:", x);
{
    let x = 20;
    print("Inner shadowed x:", x);
}
{
    x = x + 5;
}
print("Updated outer x:", x);
```

Output

```text
Outer x: 10
Inner shadowed x: 20
Updated outer x: 15
```

See [all eight demonstration programs and expected outputs](../examples/README.md).

## 16. Language limitations

- Variables hold numbers only. String literals can appear directly in `print`, but cannot be stored, concatenated or compared.
- Numeric literals use decimal notation. Write `1000` instead of `1e3`. Division uses floating-point arithmetic, so `5 / 2` gives `2.5`.
- MiniLang has no arrays, user-defined functions or interactive input.
- Use `while` for repetition. There are no `for`, `break` or `continue` statements.
