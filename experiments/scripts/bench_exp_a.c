#include "ast.h"
#include "environment.h"
#include "error.h"
#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include "source.h"
#include "token.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static size_t count_ast_nodes(const ASTNode *node) {
    if (!node) return 0;
    size_t count = 1;
    switch (node->type) {
        case AST_PROGRAM:
            for (size_t i = 0; i < node->as.program.count; ++i)
                count += count_ast_nodes(node->as.program.items[i]);
            break;
        case AST_BLOCK:
            for (size_t i = 0; i < node->as.block.count; ++i)
                count += count_ast_nodes(node->as.block.stmts[i]);
            break;
        case AST_LET_DECL:
            count += count_ast_nodes(node->as.let_decl.init);
            break;
        case AST_ASSIGN:
            count += count_ast_nodes(node->as.assign.value);
            break;
        case AST_PRINT_STMT:
            for (size_t i = 0; i < node->as.print_stmt.count; ++i) {
                if (!node->as.print_stmt.items[i].is_string) {
                    count += count_ast_nodes(node->as.print_stmt.items[i].expr);
                }
            }
            break;
        case AST_IF_STMT:
            count += count_ast_nodes(node->as.if_stmt.condition);
            count += count_ast_nodes(node->as.if_stmt.then_branch);
            count += count_ast_nodes(node->as.if_stmt.else_branch);
            break;
        case AST_WHILE_STMT:
            count += count_ast_nodes(node->as.while_stmt.condition);
            count += count_ast_nodes(node->as.while_stmt.body);
            break;
        case AST_UNARY_EXPR:
            count += count_ast_nodes(node->as.unary_expr.operand);
            break;
        case AST_BINARY_EXPR:
            count += count_ast_nodes(node->as.binary_expr.left);
            count += count_ast_nodes(node->as.binary_expr.right);
            break;
        case AST_NUMBER_EXPR:
        case AST_VAR_EXPR:
            break;
    }
    return count;
}

int main(int argc, char *argv[]) {
    int trials = (argc > 1) ? atoi(argv[1]) : 7;
    if (trials < 5) trials = 5;

    const int sizes[] = {100, 1000, 10000};
    const char *files[] = {
        "experiments/data/exp_a_100.ml",
        "experiments/data/exp_a_1000.ml",
        "experiments/data/exp_a_10000.ml"
    };

    FILE *csv = fopen("experiments/data/exp_a_results.csv", "w");
    if (!csv) {
        fprintf(stderr, "Failed to open experiments/data/exp_a_results.csv\n");
        return 1;
    }
    fprintf(csv, "assignments,trial,token_count,ast_node_count,lexer_ms,parser_ms,exec_ms,total_ms\n");

    FILE *null_out = fopen("NUL", "w");
    if (!null_out) null_out = stdout;

    for (size_t s = 0; s < 3; ++s) {
        for (int t = 1; t <= trials; ++t) {
            MiniError err;
            SourceBuffer src;
            TokenList tokens;
            ASTNode *ast = NULL;
            Environment env = {NULL};

            error_init(&err);
            memset(&src, 0, sizeof(src));
            token_list_init(&tokens);

            if (!source_load_file(files[s], &src, &err)) {
                error_print(&err, NULL, stderr);
                return 1;
            }

            double t0 = now_ms();
            if (!lexer_tokenize(&src, &tokens, &err)) {
                error_print(&err, &src, stderr);
                return 1;
            }
            double t1 = now_ms();

            ast = parse_tokens(&tokens);
            double t2 = now_ms();
            if (!ast) return 1;

            size_t tok_count = tokens.count;
            size_t ast_nodes = count_ast_nodes(ast);

            if (!env_init(&env)) return 1;
            InterpreterConfig cfg = {
                .max_steps = 1000000U,
                .filename = files[s],
                .out = null_out
            };
            InterpreterResult res;
            double t3 = now_ms();
            if (!interpreter_execute(ast, &env, &cfg, &res, &err)) {
                error_print(&err, &src, stderr);
                return 1;
            }
            double t4 = now_ms();

            double lex_ms = t1 - t0;
            double par_ms = t2 - t1;
            double exe_ms = t4 - t3;
            double tot_ms = lex_ms + par_ms + exe_ms;

            fprintf(csv, "%d,%d,%zu,%zu,%.6f,%.6f,%.6f,%.6f\n",
                    sizes[s], t, tok_count, ast_nodes, lex_ms, par_ms, exe_ms, tot_ms);

            env_free(&env);
            ast_free(ast);
            token_list_free(&tokens);
            source_free(&src);
        }
    }

    if (null_out != stdout) fclose(null_out);
    fclose(csv);
    printf("Saved experiments/data/exp_a_results.csv (%d trials per size)\n", trials);
    return 0;
}
