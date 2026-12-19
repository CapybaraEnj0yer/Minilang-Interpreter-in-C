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

#include "ast.h"
#include "environment.h"
#include "error.h"
#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include "source.h"
#include "token.h"

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MINILANG_DEFAULT_MAX_STEPS ((size_t)1000000U)

typedef enum {
    CLI_MODE_RUN = 0,
    CLI_MODE_TOKENS,
    CLI_MODE_AST,
    CLI_MODE_CHECK
} CliMode;

typedef struct {
    CliMode mode;
    bool mode_explicit;
    bool show_help;
    size_t max_steps;
    const char *filepath;
} CliOptions;

static void print_usage(const char *prog_name, FILE *out) {
    const char *name = (prog_name && prog_name[0] != '\0') ? prog_name : "minilang";
    fprintf(out,
            "Usage:\n"
            "  %s <program.ml>                Run MiniLang program\n"
            "  %s --tokens <program.ml>       Tokenize and print token table\n"
            "  %s --ast <program.ml>          Parse and print indented AST\n"
            "  %s --check <program.ml>        Validate lexical and syntax rules only\n"
            "  %s --max-steps <N> <program.ml>\n"
            "                                 Set execution step limit (default: %zu)\n"
            "  %s --help                      Display this help message\n",
            name, name, name, name, name, MINILANG_DEFAULT_MAX_STEPS, name);
}

static bool parse_positive_size(const char *arg, size_t *out_val) {
    if (!arg || arg[0] == '\0') {
        return false;
    }

    for (size_t i = 0; arg[i] != '\0'; ++i) {
        if (arg[i] < '0' || arg[i] > '9') {
            return false;
        }
    }

    errno = 0;
    char *endptr = NULL;
    unsigned long long parsed = strtoull(arg, &endptr, 10);
    if (errno == ERANGE || !endptr || *endptr != '\0') {
        return false;
    }
    if (parsed == 0 || parsed > (unsigned long long)SIZE_MAX) {
        return false;
    }

    *out_val = (size_t)parsed;
    return true;
}

static bool set_cli_mode(CliOptions *opts, CliMode new_mode, const char *flag,
                         const char *prog_name, MiniError *err) {
    if (opts->mode_explicit && opts->mode != new_mode) {
        error_set_fmt(err, ERR_FILE, prog_name, 0, 0,
                      "conflicting mode flag '%s'", flag);
        return false;
    }
    opts->mode = new_mode;
    opts->mode_explicit = true;
    return true;
}

static bool parse_cli_args(int argc, char *argv[], CliOptions *opts, MiniError *err) {
    const char *prog_name = (argc > 0 && argv[0]) ? argv[0] : "minilang";

    opts->mode = CLI_MODE_RUN;
    opts->mode_explicit = false;
    opts->show_help = false;
    opts->max_steps = MINILANG_DEFAULT_MAX_STEPS;
    opts->filepath = NULL;

    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];

        if (strcmp(arg, "--help") == 0) {
            opts->show_help = true;
            return true;
        } else if (strcmp(arg, "--tokens") == 0) {
            if (!set_cli_mode(opts, CLI_MODE_TOKENS, arg, prog_name, err)) {
                return false;
            }
        } else if (strcmp(arg, "--ast") == 0) {
            if (!set_cli_mode(opts, CLI_MODE_AST, arg, prog_name, err)) {
                return false;
            }
        } else if (strcmp(arg, "--check") == 0) {
            if (!set_cli_mode(opts, CLI_MODE_CHECK, arg, prog_name, err)) {
                return false;
            }
        } else if (strcmp(arg, "--max-steps") == 0) {
            if (i + 1 >= argc) {
                error_set(err, ERR_FILE, prog_name, 0, 0,
                          "missing positive integer value after '--max-steps'");
                return false;
            }
            const char *val_str = argv[++i];
            if (!parse_positive_size(val_str, &opts->max_steps)) {
                error_set_fmt(err, ERR_RESOURCE_LIMIT, prog_name, 0, 0,
                              "invalid '--max-steps' value '%s' (expected positive integer)",
                              val_str);
                return false;
            }
        } else if (arg[0] == '-') {
            error_set_fmt(err, ERR_FILE, prog_name, 0, 0,
                          "unknown option '%s' (use --help for usage)", arg);
            return false;
        } else if (opts->filepath != NULL) {
            error_set_fmt(err, ERR_FILE, prog_name, 0, 0,
                          "unexpected extra argument '%s'", arg);
            return false;
        } else {
            opts->filepath = arg;
        }
    }

    if (opts->filepath == NULL) {
        error_set(err, ERR_FILE, prog_name, 0, 0,
                  "missing source file path (use --help for usage)");
        return false;
    }

    return true;
}

static int execute_program(const ASTNode *ast, size_t max_steps,
                           const SourceBuffer *src, Environment *env,
                           MiniError *err) {
    const char *filename = (src && src->filename) ? src->filename : "<minilang>";
    if (!env_init(env)) {
        error_set(err, ERR_RUNTIME, filename, 0, 0,
                  "out of memory initializing runtime environment");
        error_print(err, NULL, stderr);
        return 1;
    }

    InterpreterConfig config = {
        .max_steps = max_steps,
        .filename = filename,
        .out = stdout
    };
    InterpreterResult result;
    if (!interpreter_execute(ast, env, &config, &result, err)) {
        error_print(err, src, stderr);
        return 1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    int exit_code = 1;
    CliOptions opts;
    MiniError err;
    SourceBuffer src;
    TokenList tokens;
    ASTNode *ast = NULL;
    Environment env = { NULL };

    error_init(&err);
    memset(&src, 0, sizeof(src));
    token_list_init(&tokens);

    if (!parse_cli_args(argc, argv, &opts, &err)) {
        error_print(&err, NULL, stderr);
        goto cleanup;
    }

    if (opts.show_help) {
        print_usage((argc > 0) ? argv[0] : "minilang", stdout);
        exit_code = 0;
        goto cleanup;
    }

    if (!source_load_file(opts.filepath, &src, &err)) {
        error_print(&err, NULL, stderr);
        goto cleanup;
    }

    if (!lexer_tokenize(&src, &tokens, &err)) {
        error_print(&err, &src, stderr);
        goto cleanup;
    }

    if (opts.mode == CLI_MODE_TOKENS) {
        token_list_print(&tokens, stdout);
        exit_code = 0;
        goto cleanup;
    }

    ast = parse_tokens(&tokens);
    if (!ast) {
        /* Parser currently prints syntax/nesting diagnostics to stderr. */
        goto cleanup;
    }

    if (opts.mode == CLI_MODE_AST) {
        ast_print(ast, stdout, 0);
        exit_code = 0;
        goto cleanup;
    }

    if (opts.mode == CLI_MODE_CHECK) {
        exit_code = 0;
        goto cleanup;
    }

    exit_code = execute_program(ast, opts.max_steps, &src, &env, &err);

cleanup:
    env_free(&env);
    ast_free(ast);
    token_list_free(&tokens);
    source_free(&src);
    return exit_code;
}
