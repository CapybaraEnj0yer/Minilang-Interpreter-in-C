#ifndef MINILANG_ENVIRONMENT_H
#define MINILANG_ENVIRONMENT_H

#include <stdbool.h>

/*
 * Module: environment
 * Lead Owner: Student 3 (Runtime, CLI & Integration Lead)
 * Reviewer:   Student 1
 *
 * Responsibility:
 *   - Linked stack of lexical scopes
 *   - Variable declaration (duplicate check in current scope)
 *   - Variable lookup & assignment across enclosing scopes (shadowing support)
 *
 * Memory Ownership Contract:
 *   - Environment owns scope frames and variable name copies; popped on block exit.
 */

typedef struct Variable {
    char *name;
    double value;
    struct Variable *next;
} Variable;

typedef struct Scope {
    Variable *vars;
    struct Scope *parent;
} Scope;

typedef struct Environment {
    Scope *current;
} Environment;

/* Initializes env with an empty global scope. Returns false on allocation failure. */
bool env_init(Environment *env);

/* Frees all scopes and variable bindings owned by env, resetting current to NULL. */
void env_free(Environment *env);

/* Pushes a new nested block scope onto env. Returns false on allocation failure. */
bool env_push_scope(Environment *env);

/* Pops and frees the innermost block scope (cannot pop the global root scope). */
bool env_pop_scope(Environment *env);

/*
 * Declares `name` with `value` in the current innermost scope.
 * Fails (returns false) if `name` is already defined in the current scope
 * or on allocation failure. Shadowing outer scopes is permitted.
 */
bool env_define(Environment *env, const char *name, double value);

/*
 * Looks up `name` from innermost scope to outermost scope.
 * Writes its value to `out_value` (if non-NULL) and returns true if found.
 */
bool env_get(const Environment *env, const char *name, double *out_value);

/*
 * Updates `name` in the nearest enclosing scope where it is defined.
 * Returns false if `name` is undeclared in all reachable scopes.
 */
bool env_assign(Environment *env, const char *name, double value);

#endif /* MINILANG_ENVIRONMENT_H */
