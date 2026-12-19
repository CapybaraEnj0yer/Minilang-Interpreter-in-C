#ifndef MINILANG_INTERPRETER_H
#define MINILANG_INTERPRETER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "ast.h"
#include "environment.h"
#include "error.h"

/*
 * Module: interpreter
 * Lead Owner: Student 3 (Runtime, CLI & Integration Lead)
 * Reviewer:   Student 1
 *
 * Responsibility:
 *   - AST execution without mutating the AST
 *   - Short-circuit && and || evaluation
 *   - While-loop re-execution with per-iteration block scope
 *   - Execution step counter (--max-steps), division-by-zero & NaN/Inf guards
 *
 * Memory Ownership Contract:
 *   - Reads AST without mutating it; updates Environment; propagates MiniError.
 */

typedef struct {
    size_t max_steps;       /* Execution step limit (0 = unlimited) */
    const char *filename;   /* Borrowed source filename for error diagnostics */
    FILE *out;              /* Output stream for print() (defaults to stdout if NULL) */
} InterpreterConfig;

typedef struct {
    size_t steps_executed;  /* Number of executed statements and loop condition checks */
    bool had_error;         /* True when execution terminated due to an error */
} InterpreterResult;

/*
 * Executes `program` against an initialized `env` without mutating the AST.
 * If `config` is NULL, defaults to unlimited steps, "<minilang>", and stdout.
 * Populates `out_result` (if non-NULL) and `err` (on failure) and returns true
 * on clean completion or false on runtime/resource-limit error.
 */
bool interpreter_execute(const ASTNode *program,
                         Environment *env,
                         const InterpreterConfig *config,
                         InterpreterResult *out_result,
                         MiniError *err);

#endif /* MINILANG_INTERPRETER_H */
