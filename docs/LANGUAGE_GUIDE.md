# MiniLang Language Guide (Lexical & Core Syntax Specification)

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
All errors follow the uniform diagnostic format with a 1-based line and column number and a tab-aligned caret (`^`) pointing to the offending token:

```text
<filename>:<line>:<column>: <Category>: <detail>
  <source line>
  ^
```

- **`File error`:** Missing or unreadable input path, directory path instead of a regular file, or file size exceeding `1,048,576` bytes (`1 MiB`).
- **`Lexical error`:** Unrecognized character (e.g., `@`, standalone `&` or `|`), malformed numeric literal (e.g., `3.`, `.5`, `2value`), numeric overflow (`ERANGE`), unterminated string literal, or unsupported escape sequence.
