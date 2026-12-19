/*
 * Module: environment
 * Lead Owner: Student 3 (Runtime, CLI & Integration Lead)
 * Reviewer:   Student 1
 *
 * Implements lexical scope stack (push/pop), duplicate declaration checks,
 * variable lookup, and assignment with shadowing declared in include/environment.h.
 */

#include "environment.h"

#include <stdlib.h>
#include <string.h>

static char *env_strdup(const char *s) {
    if (!s) {
        return NULL;
    }
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy) {
        memcpy(copy, s, len);
    }
    return copy;
}

static void free_scope_vars(Scope *scope) {
    Variable *var = scope->vars;
    while (var) {
        Variable *next = var->next;
        free(var->name);
        free(var);
        var = next;
    }
    scope->vars = NULL;
}

static Variable *find_in_scope(const Scope *scope, const char *name) {
    for (Variable *var = scope->vars; var != NULL; var = var->next) {
        if (strcmp(var->name, name) == 0) {
            return var;
        }
    }
    return NULL;
}

static Variable *find_in_chain(const Environment *env, const char *name) {
    if (!env || !name) {
        return NULL;
    }
    for (Scope *scope = env->current; scope != NULL; scope = scope->parent) {
        Variable *found = find_in_scope(scope, name);
        if (found) {
            return found;
        }
    }
    return NULL;
}

bool env_init(Environment *env) {
    if (!env) {
        return false;
    }
    Scope *global = (Scope *)calloc(1, sizeof(Scope));
    if (!global) {
        env->current = NULL;
        return false;
    }
    env->current = global;
    return true;
}

void env_free(Environment *env) {
    if (!env) {
        return;
    }
    Scope *scope = env->current;
    while (scope) {
        Scope *parent = scope->parent;
        free_scope_vars(scope);
        free(scope);
        scope = parent;
    }
    env->current = NULL;
}

bool env_push_scope(Environment *env) {
    if (!env || !env->current) {
        return false;
    }
    Scope *scope = (Scope *)calloc(1, sizeof(Scope));
    if (!scope) {
        return false;
    }
    scope->parent = env->current;
    env->current = scope;
    return true;
}

bool env_pop_scope(Environment *env) {
    if (!env || !env->current || !env->current->parent) {
        return false;
    }
    Scope *popped = env->current;
    env->current = popped->parent;
    free_scope_vars(popped);
    free(popped);
    return true;
}

bool env_define(Environment *env, const char *name, double value) {
    if (!env || !env->current || !name || name[0] == '\0') {
        return false;
    }
    if (find_in_scope(env->current, name) != NULL) {
        return false;
    }

    Variable *var = (Variable *)malloc(sizeof(Variable));
    if (!var) {
        return false;
    }
    var->name = env_strdup(name);
    if (!var->name) {
        free(var);
        return false;
    }
    var->value = value;
    var->next = env->current->vars;
    env->current->vars = var;
    return true;
}

bool env_get(const Environment *env, const char *name, double *out_value) {
    Variable *var = find_in_chain(env, name);
    if (!var) {
        return false;
    }
    if (out_value) {
        *out_value = var->value;
    }
    return true;
}

bool env_assign(Environment *env, const char *name, double value) {
    Variable *var = find_in_chain(env, name);
    if (!var) {
        return false;
    }
    var->value = value;
    return true;
}
