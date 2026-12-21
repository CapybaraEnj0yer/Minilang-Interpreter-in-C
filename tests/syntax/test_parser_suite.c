#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "source.h"
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "error.h"

static int run_parse_case(const char *code, int expect_ok) {
    SourceBuffer src;
    memset(&src, 0, sizeof(src));
    MiniError err;
    memset(&err, 0, sizeof(err));

    if (!source_load_string("<test>", code, &src, &err)) {
        return expect_ok ? 0 : 1;
    }

    TokenList tokens;
    token_list_init(&tokens);

    bool lex_ok = lexer_tokenize(&src, &tokens, &err);
    ASTNode *root = NULL;
    if (lex_ok) {
        root = parse_tokens(&tokens);
    }
    int actual_ok = (lex_ok && root != NULL) ? 1 : 0;

    if (root) ast_free(root);
    token_list_free(&tokens);
    source_free(&src);
    return actual_ok == expect_ok;
}

int main(void) {
    assert(run_parse_case("let x = 1 + 2 * 3;", 1));
    assert(run_parse_case("let y = -5; let z = !0;", 1));
    assert(run_parse_case("{ let a = 1; { let b = 2; } }", 1));
    assert(run_parse_case("let x = (1 + 2 * ;", 0));
    assert(run_parse_case("let x = (1 + (2 * 3);", 0));
    assert(run_parse_case("let x = 10 + * 5;", 0));
    printf("Parser suite: 6/6 assertions passed\n");
    return 0;
}
