/*
 * Module: interpreter
 * Lead Owner: Student 3 (Runtime, CLI & Integration Lead)
 * Reviewer:   Student 1
 *
 * Implements AST traversal and execution declared in include/interpreter.h.
 */

#include "interpreter.h"

#include <math.h>
#include <stdlib.h>

#define PRINT_STACK_CAP 16U

typedef struct {
    Environment *env;
    size_t max_steps;
    size_t steps;
    const char *filename;
    FILE *out;
    MiniError *err;
} InterpContext;

static size_t node_line(const ASTNode *node) {
    return (node && node->line > 0) ? (size_t)node->line : (size_t)1;
}

static size_t node_col(const ASTNode *node) {
    return (node && node->col > 0) ? (size_t)node->col : (size_t)1;
}

static bool is_truthy(double val) {
    return val != 0.0;
}

static double normalize_zero(double val) {
    return (val == 0.0) ? 0.0 : val;
}

static bool charge_step(InterpContext *ctx, const ASTNode *node) {
    if (ctx->max_steps > 0 && ctx->steps >= ctx->max_steps) {
        error_set_fmt(ctx->err, ERR_RESOURCE_LIMIT, ctx->filename,
                      node_line(node), node_col(node),
                      "execution step limit exceeded (%zu steps)", ctx->max_steps);
        return false;
    }
    ctx->steps++;
    return true;
}

static bool eval_expr(InterpContext *ctx, const ASTNode *node, double *out_val);
static bool exec_stmt(InterpContext *ctx, const ASTNode *node);

static bool eval_unary(InterpContext *ctx, const ASTNode *node, double *out_val) {
    double operand = 0.0;
    if (!eval_expr(ctx, node->as.unary_expr.operand, &operand)) {
        return false;
    }

    double res = 0.0;
    switch (node->as.unary_expr.op) {
        case AST_UNARY_PLUS:
            res = operand;
            break;
        case AST_UNARY_MINUS:
            res = -operand;
            break;
        case AST_UNARY_NOT:
            res = is_truthy(operand) ? 0.0 : 1.0;
            break;
        default:
            error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node), "unknown unary operator");
            return false;
    }

    if (!isfinite(res)) {
        error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                  node_line(node), node_col(node),
                  "unary result is not finite (overflow or NaN)");
        return false;
    }

    *out_val = normalize_zero(res);
    return true;
}

static bool eval_binary(InterpContext *ctx, const ASTNode *node, double *out_val) {
    ASTBinaryOp op = node->as.binary_expr.op;

    if (op == AST_BIN_AND) {
        double left = 0.0;
        if (!eval_expr(ctx, node->as.binary_expr.left, &left)) {
            return false;
        }
        if (!is_truthy(left)) {
            *out_val = 0.0;
            return true;
        }
        double right = 0.0;
        if (!eval_expr(ctx, node->as.binary_expr.right, &right)) {
            return false;
        }
        *out_val = is_truthy(right) ? 1.0 : 0.0;
        return true;
    }

    if (op == AST_BIN_OR) {
        double left = 0.0;
        if (!eval_expr(ctx, node->as.binary_expr.left, &left)) {
            return false;
        }
        if (is_truthy(left)) {
            *out_val = 1.0;
            return true;
        }
        double right = 0.0;
        if (!eval_expr(ctx, node->as.binary_expr.right, &right)) {
            return false;
        }
        *out_val = is_truthy(right) ? 1.0 : 0.0;
        return true;
    }

    double left = 0.0;
    double right = 0.0;
    if (!eval_expr(ctx, node->as.binary_expr.left, &left)) {
        return false;
    }
    if (!eval_expr(ctx, node->as.binary_expr.right, &right)) {
        return false;
    }

    double res = 0.0;
    switch (op) {
        case AST_BIN_ADD: res = left + right; break;
        case AST_BIN_SUB: res = left - right; break;
        case AST_BIN_MUL: res = left * right; break;
        case AST_BIN_DIV:
            if (right == 0.0) {
                error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                          node_line(node), node_col(node), "division by zero");
                return false;
            }
            res = left / right;
            break;
        case AST_BIN_LT: res = (left < right) ? 1.0 : 0.0; break;
        case AST_BIN_LE: res = (left <= right) ? 1.0 : 0.0; break;
        case AST_BIN_GT: res = (left > right) ? 1.0 : 0.0; break;
        case AST_BIN_GE: res = (left >= right) ? 1.0 : 0.0; break;
        case AST_BIN_EQ: res = (left == right) ? 1.0 : 0.0; break;
        case AST_BIN_NE: res = (left != right) ? 1.0 : 0.0; break;
        default:
            error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node), "unknown binary operator");
            return false;
    }

    if (!isfinite(res)) {
        error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                  node_line(node), node_col(node),
                  "arithmetic result is not finite (overflow or NaN)");
        return false;
    }

    *out_val = normalize_zero(res);
    return true;
}

static bool eval_expr(InterpContext *ctx, const ASTNode *node, double *out_val) {
    if (!node || !out_val) {
        error_set(ctx->err, ERR_RUNTIME, ctx->filename, 1, 1,
                  "invalid expression node during execution");
        return false;
    }

    switch (node->type) {
        case AST_NUMBER_EXPR: {
            double v = node->as.number_expr.value;
            if (!isfinite(v)) {
                error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                          node_line(node), node_col(node),
                          "numeric literal is not finite");
                return false;
            }
            *out_val = normalize_zero(v);
            return true;
        }

        case AST_VAR_EXPR: {
            const char *name = node->as.var_expr.name;
            double v = 0.0;
            if (!env_get(ctx->env, name, &v)) {
                error_set_fmt(ctx->err, ERR_RUNTIME, ctx->filename,
                              node_line(node), node_col(node),
                              "undeclared variable '%s'", name ? name : "");
                return false;
            }
            *out_val = normalize_zero(v);
            return true;
        }

        case AST_UNARY_EXPR:
            return eval_unary(ctx, node, out_val);

        case AST_BINARY_EXPR:
            return eval_binary(ctx, node, out_val);

        default:
            error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node),
                      "unexpected AST node in expression");
            return false;
    }
}

static bool exec_block(InterpContext *ctx, const ASTNode *node) {
    if (!charge_step(ctx, node)) {
        return false;
    }
    if (!env_push_scope(ctx->env)) {
        error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                  node_line(node), node_col(node),
                  "out of memory pushing lexical scope");
        return false;
    }

    bool ok = true;
    for (size_t i = 0; i < node->as.block.count; ++i) {
        if (!exec_stmt(ctx, node->as.block.stmts[i])) {
            ok = false;
            break;
        }
    }

    env_pop_scope(ctx->env);
    return ok;
}

static bool exec_let(InterpContext *ctx, const ASTNode *node) {
    if (!charge_step(ctx, node)) {
        return false;
    }

    /* Evaluate initializer before defining so `let x = x + 1;` reads outer x. */
    double init_val = 0.0;
    if (!eval_expr(ctx, node->as.let_decl.init, &init_val)) {
        return false;
    }

    const char *name = node->as.let_decl.name;
    if (!env_define(ctx->env, name, init_val)) {
        error_set_fmt(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node),
                      "variable '%s' is already declared in this scope",
                      name ? name : "");
        return false;
    }
    return true;
}

static bool exec_assign(InterpContext *ctx, const ASTNode *node) {
    if (!charge_step(ctx, node)) {
        return false;
    }

    double val = 0.0;
    if (!eval_expr(ctx, node->as.assign.value, &val)) {
        return false;
    }

    const char *name = node->as.assign.name;
    if (!env_assign(ctx->env, name, val)) {
        error_set_fmt(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node),
                      "assignment to undeclared variable '%s'",
                      name ? name : "");
        return false;
    }
    return true;
}

static bool exec_print(InterpContext *ctx, const ASTNode *node) {
    if (!charge_step(ctx, node)) {
        return false;
    }

    size_t count = node->as.print_stmt.count;
    double stack_vals[PRINT_STACK_CAP];
    double *heap_vals = NULL;
    double *vals = stack_vals;

    if (count > PRINT_STACK_CAP) {
        heap_vals = (double *)malloc(count * sizeof(double));
        if (!heap_vals) {
            error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node),
                      "out of memory evaluating print arguments");
            return false;
        }
        vals = heap_vals;
    }

    /* Evaluate all expression items first so errors do not leave partial output. */
    for (size_t i = 0; i < count; ++i) {
        const ASTPrintItem *item = &node->as.print_stmt.items[i];
        if (!item->is_string) {
            if (!eval_expr(ctx, item->expr, &vals[i])) {
                free(heap_vals);
                return false;
            }
        }
    }

    for (size_t i = 0; i < count; ++i) {
        const ASTPrintItem *item = &node->as.print_stmt.items[i];
        if (i > 0) {
            fputc(' ', ctx->out);
        }
        if (item->is_string) {
            fputs(item->str_literal ? item->str_literal : "", ctx->out);
        } else {
            fprintf(ctx->out, "%.15g", normalize_zero(vals[i]));
        }
    }
    fputc('\n', ctx->out);

    free(heap_vals);
    return true;
}

static bool exec_if(InterpContext *ctx, const ASTNode *node) {
    if (!charge_step(ctx, node)) {
        return false;
    }

    double cond = 0.0;
    if (!eval_expr(ctx, node->as.if_stmt.condition, &cond)) {
        return false;
    }

    if (is_truthy(cond)) {
        return exec_stmt(ctx, node->as.if_stmt.then_branch);
    }
    if (node->as.if_stmt.else_branch) {
        return exec_stmt(ctx, node->as.if_stmt.else_branch);
    }
    return true;
}

static bool exec_while(InterpContext *ctx, const ASTNode *node) {
    if (!charge_step(ctx, node)) {
        return false;
    }

    const ASTNode *cond_node = node->as.while_stmt.condition;
    const ASTNode *step_node = cond_node ? cond_node : node;

    while (1) {
        if (!charge_step(ctx, step_node)) {
            return false;
        }

        double cond = 0.0;
        if (!eval_expr(ctx, cond_node, &cond)) {
            return false;
        }
        if (!is_truthy(cond)) {
            break;
        }

        if (!exec_stmt(ctx, node->as.while_stmt.body)) {
            return false;
        }
    }
    return true;
}

static bool exec_stmt(InterpContext *ctx, const ASTNode *node) {
    if (!node) {
        error_set(ctx->err, ERR_RUNTIME, ctx->filename, 1, 1,
                  "null AST statement node");
        return false;
    }

    switch (node->type) {
        case AST_PROGRAM:
            for (size_t i = 0; i < node->as.program.count; ++i) {
                if (!exec_stmt(ctx, node->as.program.items[i])) {
                    return false;
                }
            }
            return true;

        case AST_BLOCK:
            return exec_block(ctx, node);

        case AST_LET_DECL:
            return exec_let(ctx, node);

        case AST_ASSIGN:
            return exec_assign(ctx, node);

        case AST_PRINT_STMT:
            return exec_print(ctx, node);

        case AST_IF_STMT:
            return exec_if(ctx, node);

        case AST_WHILE_STMT:
            return exec_while(ctx, node);

        default:
            error_set(ctx->err, ERR_RUNTIME, ctx->filename,
                      node_line(node), node_col(node),
                      "unexpected AST node in statement position");
            return false;
    }
}

bool interpreter_execute(const ASTNode *program,
                         Environment *env,
                         const InterpreterConfig *config,
                         InterpreterResult *out_result,
                         MiniError *err) {
    if (out_result) {
        out_result->steps_executed = 0;
        out_result->had_error = false;
    }

    const char *filename = (config && config->filename) ? config->filename : "<minilang>";
    size_t max_steps = config ? config->max_steps : 0;
    FILE *out = (config && config->out) ? config->out : stdout;

    if (!program || !env || !env->current) {
        error_set(err, ERR_RUNTIME, filename, 1, 1,
                  "invalid program AST or uninitialized runtime environment");
        if (out_result) {
            out_result->had_error = true;
        }
        return false;
    }

    InterpContext ctx = {
        .env = env,
        .max_steps = max_steps,
        .steps = 0,
        .filename = filename,
        .out = out,
        .err = err
    };

    bool ok = exec_stmt(&ctx, program);
    if (out_result) {
        out_result->steps_executed = ctx.steps;
        out_result->had_error = !ok;
    }
    return ok;
}
