#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "environment.h"
#include "error.h"
#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include "source.h"
#include "token.h"

static int g_total = 0;
static int g_passed = 0;

#define ASSERT_TRUE(cond, label) do { \
    g_total++; \
    if (cond) { \
        g_passed++; \
    } else { \
        fprintf(stderr, "[FAIL] %s (line %d): %s\n", label, __LINE__, #cond); \
    } \
} while (0)

static bool run_source(const char *name,
                       const char *code,
                       size_t max_steps,
                       Environment *env,
                       InterpreterResult *out_res,
                       MiniError *err,
                       char *out_buf,
                       size_t out_buf_cap) {
    SourceBuffer sb;
    TokenList tokens;
    ASTNode *ast = NULL;
    FILE *tmp = NULL;
    bool ok = false;

    error_init(err);
    memset(&sb, 0, sizeof(sb));
    token_list_init(&tokens);

    if (out_buf && out_buf_cap > 0) {
        out_buf[0] = '\0';
    }

    if (!source_load_string(name, code, &sb, err)) {
        goto cleanup;
    }
    if (!lexer_tokenize(&sb, &tokens, err)) {
        goto cleanup;
    }
    ast = parse_tokens(&tokens);
    if (!ast) {
        goto cleanup;
    }

    tmp = tmpfile();
    InterpreterConfig cfg = {
        .max_steps = max_steps,
        .filename = name,
        .out = tmp ? tmp : stdout
    };
    ok = interpreter_execute(ast, env, &cfg, out_res, err);

    if (tmp && out_buf && out_buf_cap > 1) {
        fflush(tmp);
        rewind(tmp);
        size_t n = fread(out_buf, 1, out_buf_cap - 1, tmp);
        out_buf[n] = '\0';
    }

cleanup:
    if (tmp) {
        fclose(tmp);
    }
    ast_free(ast);
    token_list_free(&tokens);
    source_free(&sb);
    return ok;
}

static void test_environment_scoping(void) {
    Environment env;
    double val = 0.0;

    ASSERT_TRUE(env_init(&env), "E1 env_init");
    ASSERT_TRUE(!env_pop_scope(&env), "E2 cannot pop global scope");
    ASSERT_TRUE(env_define(&env, "x", 10.0), "E3 define global x=10");
    ASSERT_TRUE(!env_define(&env, "x", 20.0), "E4 reject duplicate global x");
    ASSERT_TRUE(env_get(&env, "x", &val) && val == 10.0, "E5 get global x == 10");

    /* Nested scope shadowing and outer assignment */
    ASSERT_TRUE(env_push_scope(&env), "E6 push scope 1");
    ASSERT_TRUE(env_get(&env, "x", &val) && val == 10.0, "E7 lookup outer x from inner scope");
    ASSERT_TRUE(env_define(&env, "x", 99.0), "E8 shadow x=99 in inner scope");
    ASSERT_TRUE(env_define(&env, "y", 5.0), "E9 define inner y=5");
    ASSERT_TRUE(env_get(&env, "x", &val) && val == 99.0, "E10 inner x shadows outer");
    ASSERT_TRUE(env_assign(&env, "x", 77.0), "E11 assign updates shadowed x");
    ASSERT_TRUE(!env_assign(&env, "missing", 1.0), "E12 assign undeclared fails");

    ASSERT_TRUE(env_pop_scope(&env), "E13 pop scope 1");
    ASSERT_TRUE(env_get(&env, "x", &val) && val == 10.0, "E14 global x preserved after pop");
    ASSERT_TRUE(!env_get(&env, "y", &val), "E15 inner y gone after pop");

    /* Outer assignment from inner scope when not shadowed */
    ASSERT_TRUE(env_push_scope(&env), "E16 push scope 2");
    ASSERT_TRUE(env_assign(&env, "x", 42.0), "E17 assign updates outer x");
    ASSERT_TRUE(env_pop_scope(&env), "E18 pop scope 2");
    ASSERT_TRUE(env_get(&env, "x", &val) && val == 42.0, "E19 outer x updated");

    env_free(&env);
    ASSERT_TRUE(env.current == NULL, "E20 env_free resets current");
    ASSERT_TRUE(!env_push_scope(&env), "E21 push on freed env fails");
}

static void test_error_formatting(void) {
    MiniError err;
    SourceBuffer sb;
    char buf[512];
    FILE *tmp = tmpfile();

    error_init(&err);
    ASSERT_TRUE(err.category == ERR_NONE, "R1 error_init sets ERR_NONE");
    ASSERT_TRUE(strcmp(error_category_name(ERR_RESOURCE_LIMIT), "Resource-limit error") == 0,
                "R2 ERR_RESOURCE_LIMIT label");

    ASSERT_TRUE(source_load_string("demo.ml", "let x = 10 / 0;\n", &sb, &err),
                "R3 source_load_string");
    error_set(&err, ERR_RUNTIME, "demo.ml", 1, 12, "division by zero");

    if (tmp) {
        error_print(&err, &sb, tmp);
        fflush(tmp);
        rewind(tmp);
        size_t n = fread(buf, 1, sizeof(buf) - 1, tmp);
        buf[n] = '\0';
        fclose(tmp);

        ASSERT_TRUE(strstr(buf, "demo.ml:1:12: Runtime error: division by zero") != NULL,
                    "R4 formatted error header");
        ASSERT_TRUE(strstr(buf, "let x = 10 / 0;") != NULL && strchr(buf, '^') != NULL,
                    "R5 source snippet and caret");
    }

    /* line == 0 omits :line:col */
    tmp = tmpfile();
    error_set_fmt(&err, ERR_FILE, "missing.ml", 0, 0, "cannot access '%s'", "missing.ml");
    if (tmp) {
        error_print(&err, NULL, tmp);
        fflush(tmp);
        rewind(tmp);
        size_t n = fread(buf, 1, sizeof(buf) - 1, tmp);
        buf[n] = '\0';
        fclose(tmp);
        ASSERT_TRUE(strcmp(buf, "missing.ml: File error: cannot access 'missing.ml'\n") == 0,
                    "R6 line 0 omits :line:col");
    }

    source_free(&sb);
}

static void test_execution_and_short_circuit(void) {
    Environment env;
    InterpreterResult res;
    MiniError err;
    char out[1024];

    ASSERT_TRUE(env_init(&env), "X1 env_init");
    const char *prog =
        "let x = 10;\n"
        "{\n"
        "    let x = x + 5;\n"
        "    print(\"inner\", x);\n"
        "}\n"
        "let z = 0;\n"
        "if (z != 0 && (10 / z) > 1) {\n"
        "    print(\"bad\");\n"
        "} else {\n"
        "    if (z == 0 || (10 / z) > 1) {\n"
        "        print(\"ok\", x);\n"
        "    }\n"
        "}\n";

    ASSERT_TRUE(run_source("sc.ml", prog, 1000, &env, &res, &err, out, sizeof(out)),
                "X2 short-circuit & shadowing execute");
    ASSERT_TRUE(!res.had_error && res.steps_executed > 0, "X3 result stats");
    ASSERT_TRUE(strcmp(out, "inner 15\nok 10\n") == 0, "X4 expected output");
    env_free(&env);
}

static void test_runtime_and_resource_errors(void) {
    Environment env;
    InterpreterResult res;
    MiniError err;
    char out[256];

    /* Division by zero inside print evaluates before printing partial output */
    ASSERT_TRUE(env_init(&env), "F1 env_init");
    ASSERT_TRUE(!run_source("div0.ml", "print(\"start:\", 10 / 0);\n", 1000,
                            &env, &res, &err, out, sizeof(out)),
                "F2 div0 fails");
    ASSERT_TRUE(err.category == ERR_RUNTIME && res.had_error, "F3 ERR_RUNTIME on div0");
    ASSERT_TRUE(out[0] == '\0', "F4 no partial print output on div0");
    env_free(&env);

    /* Step limit exceeded on infinite loop */
    ASSERT_TRUE(env_init(&env), "F5 env_init");
    ASSERT_TRUE(!run_source("loop.ml", "while (1) { let k = 1; }\n", 10,
                            &env, &res, &err, out, sizeof(out)),
                "F6 infinite loop stops at step limit");
    ASSERT_TRUE(err.category == ERR_RESOURCE_LIMIT && res.steps_executed == 10,
                "F7 ERR_RESOURCE_LIMIT at exact step budget");
    env_free(&env);

    /* Duplicate declaration in nested block pops cleanly on error */
    ASSERT_TRUE(env_init(&env), "F8 env_init");
    ASSERT_TRUE(!run_source("dup.ml", "{ let a = 1; let a = 2; }\n", 100,
                            &env, &res, &err, out, sizeof(out)),
                "F9 duplicate in block fails");
    ASSERT_TRUE(err.category == ERR_RUNTIME && env.current != NULL && env.current->parent == NULL,
                "F10 block scope popped on error");
    env_free(&env);
}

int main(void) {
    test_environment_scoping();
    test_error_formatting();
    test_execution_and_short_circuit();
    test_runtime_and_resource_errors();

    printf("=== Student 3 Runtime, Environment & Error Test Summary ===\n");
    printf("Passed: %d / %d assertions\n", g_passed, g_total);

    return (g_passed == g_total) ? 0 : 1;
}
