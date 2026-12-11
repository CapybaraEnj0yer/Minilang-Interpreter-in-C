/*
 * Module: main
 * Lead Owner: Student 3 (Runtime, CLI & Integration Lead)
 * Reviewer:   Student 1
 *
 * Responsibility:
 *   - CLI argument parsing (--tokens, --ast, --check, --max-steps, --help)
 *   - Pipeline orchestration: source -> lexer -> parser -> interpreter
 *   - Cleanup on every exit path and exit code reporting
 */

#include "source.h"
#include "token.h"
#include "lexer.h"
#include "ast.h"
#include "parser.h"
#include "environment.h"
#include "interpreter.h"
#include "error.h"

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    /* TODO(Student 3): Parse CLI flags and orchestrate the MiniLang pipeline. */
    return 0;
}
