#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lexer.h"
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

static void test_keywords_and_case_sensitivity(void) {
    const char *src =
        "let score = 80;\n"
        "let Score = 90;\n"
        "let _var2 = 0;\n"
        "if (score < Score) { while (0) { print(score); } } else { }\n";

    SourceBuffer sb;
    MiniError err;
    TokenList list;

    ASSERT_TRUE(source_load_string("test1.ml", src, &sb, &err), "T1 load");
    ASSERT_TRUE(lexer_tokenize(&sb, &list, &err), "T1 tokenize");

    /* Expected: let score = 80 ; let Score = 90 ; let _var2 = 0 ; if ( score < Score ) { while ( 0 ) { print ( score ) ; } } else { } EOF */
    ASSERT_TRUE(list.count == 38, "T1 token count == 38");
    ASSERT_TRUE(list.items[0].type == TOK_LET && list.items[0].line == 1 && list.items[0].column == 1, "T1 let pos");
    ASSERT_TRUE(list.items[1].type == TOK_IDENTIFIER && strcmp(list.items[1].lexeme, "score") == 0, "T1 score ident");
    ASSERT_TRUE(list.items[6].type == TOK_IDENTIFIER && strcmp(list.items[6].lexeme, "Score") == 0, "T1 Score ident");
    ASSERT_TRUE(list.items[11].type == TOK_IDENTIFIER && strcmp(list.items[11].lexeme, "_var2") == 0, "T1 _var2 ident");
    ASSERT_TRUE(list.items[15].type == TOK_IF, "T1 if keyword");
    ASSERT_TRUE(list.items[22].type == TOK_WHILE, "T1 while keyword");
    ASSERT_TRUE(list.items[27].type == TOK_PRINT, "T1 print keyword");
    ASSERT_TRUE(list.items[34].type == TOK_ELSE, "T1 else keyword");
    ASSERT_TRUE(list.items[37].type == TOK_EOF && list.items[37].line == 5 && list.items[37].column == 1, "T1 EOF pos");

    token_list_free(&list);
    source_free(&sb);
}

static void test_numbers_and_adjacent_two_char_operators(void) {
    const char *src = "let x=0+42-3.14*0.5/2;let b=(x<=10&&x>=0)||!(x==5!=1);";

    SourceBuffer sb;
    MiniError err;
    TokenList list;

    ASSERT_TRUE(source_load_string("test2.ml", src, &sb, &err), "T2 load");
    ASSERT_TRUE(lexer_tokenize(&sb, &list, &err), "T2 tokenize");

    ASSERT_TRUE(list.items[3].type == TOK_NUMBER && fabs(list.items[3].number_val - 0.0) < 1e-12, "T2 num 0");
    ASSERT_TRUE(list.items[5].type == TOK_NUMBER && fabs(list.items[5].number_val - 42.0) < 1e-12, "T2 num 42");
    ASSERT_TRUE(list.items[7].type == TOK_NUMBER && fabs(list.items[7].number_val - 3.14) < 1e-12, "T2 num 3.14");
    ASSERT_TRUE(list.items[9].type == TOK_NUMBER && fabs(list.items[9].number_val - 0.5) < 1e-12, "T2 num 0.5");

    /* Check adjacent operators without spaces */
    ASSERT_TRUE(list.items[18].type == TOK_LTE, "T2 <=");
    ASSERT_TRUE(list.items[20].type == TOK_AND, "T2 &&");
    ASSERT_TRUE(list.items[22].type == TOK_GTE, "T2 >=");
    ASSERT_TRUE(list.items[25].type == TOK_OR,  "T2 ||");
    ASSERT_TRUE(list.items[26].type == TOK_NOT, "T2 !");
    ASSERT_TRUE(list.items[29].type == TOK_EQ,  "T2 ==");
    ASSERT_TRUE(list.items[31].type == TOK_NEQ, "T2 !=");

    token_list_free(&list);
    source_free(&sb);
}

static void test_comments_and_string_escapes(void) {
    const char *src =
        "// Leading comment\n"
        "print(\"Line1\\n\\t\\\"Quoted\\\"\\\\ // inside string\"); // Trailing comment\n";

    SourceBuffer sb;
    MiniError err;
    TokenList list;

    ASSERT_TRUE(source_load_string("test3.ml", src, &sb, &err), "T3 load");
    ASSERT_TRUE(lexer_tokenize(&sb, &list, &err), "T3 tokenize");

    ASSERT_TRUE(list.count == 6, "T3 token count == 6");
    ASSERT_TRUE(list.items[0].type == TOK_PRINT && list.items[0].line == 2 && list.items[0].column == 1, "T3 print line 2");
    ASSERT_TRUE(list.items[2].type == TOK_STRING, "T3 string token");
    ASSERT_TRUE(strcmp(list.items[2].lexeme, "Line1\n\t\"Quoted\"\\ // inside string") == 0, "T3 unescaped content");

    token_list_free(&list);
    source_free(&sb);
}

static void test_empty_file_and_line_lookup(void) {
    SourceBuffer sb;
    MiniError err;
    TokenList list;

    ASSERT_TRUE(source_load_string("empty.ml", "", &sb, &err), "T4 empty load");
    ASSERT_TRUE(sb.length == 0 && sb.line_count == 1, "T4 empty metadata");
    ASSERT_TRUE(lexer_tokenize(&sb, &list, &err), "T4 empty tokenize");
    ASSERT_TRUE(list.count == 1 && list.items[0].type == TOK_EOF && list.items[0].line == 1 && list.items[0].column == 1,
                "T4 empty EOF at 1:1");

    char *line1 = source_get_line_text(&sb, 1);
    ASSERT_TRUE(line1 != NULL && strcmp(line1, "") == 0, "T4 line 1 text empty");
    free(line1);

    token_list_free(&list);
    source_free(&sb);
}

static void test_lexical_errors_and_cleanup(void) {
    SourceBuffer sb;
    MiniError err;
    TokenList list;

    /* 5a: Invalid character */
    source_load_string("bad_char.ml", "let a = 1 @ 2;", &sb, &err);
    ASSERT_TRUE(!lexer_tokenize(&sb, &list, &err), "T5a reject '@'");
    ASSERT_TRUE(err.category == ERR_LEXICAL && err.line == 1 && err.column == 11, "T5a '@' at 1:11");
    ASSERT_TRUE(list.count == 0 && list.items == NULL, "T5a partial list freed");
    source_free(&sb);

    /* 5b: Number followed by identifier (2value) */
    source_load_string("bad_num.ml", "let x = 2value;", &sb, &err);
    ASSERT_TRUE(!lexer_tokenize(&sb, &list, &err), "T5b reject 2value");
    ASSERT_TRUE(err.category == ERR_LEXICAL && err.line == 1 && err.column == 10, "T5b 2value col 10");
    source_free(&sb);

    /* 5c: Trailing decimal point without fraction digits */
    source_load_string("bad_dot.ml", "let x = 3.;", &sb, &err);
    ASSERT_TRUE(!lexer_tokenize(&sb, &list, &err), "T5c reject 3.");
    ASSERT_TRUE(err.category == ERR_LEXICAL && err.line == 1 && err.column == 10, "T5c 3. col 10");
    source_free(&sb);

    /* 5d: Unterminated string */
    source_load_string("unterm.ml", "print(\"hello\nworld\");", &sb, &err);
    ASSERT_TRUE(!lexer_tokenize(&sb, &list, &err), "T5d reject unterminated string");
    ASSERT_TRUE(err.category == ERR_LEXICAL && err.line == 1 && err.column == 7, "T5d string start 1:7");
    source_free(&sb);

    /* 5e: Unsupported escape sequence */
    source_load_string("bad_esc.ml", "print(\"hello\\q\");", &sb, &err);
    ASSERT_TRUE(!lexer_tokenize(&sb, &list, &err), "T5e reject \\q escape");
    ASSERT_TRUE(err.category == ERR_LEXICAL && err.line == 1 && err.column == 13, "T5e \\q at 1:13");
    source_free(&sb);

    /* 5f: Single '&' and single '|' */
    source_load_string("single_amp.ml", "if (a & b) {}", &sb, &err);
    ASSERT_TRUE(!lexer_tokenize(&sb, &list, &err), "T5f reject single '&'");
    ASSERT_TRUE(err.category == ERR_LEXICAL && err.line == 1 && err.column == 7, "T5f '&' at 1:7");
    source_free(&sb);
}

static void test_file_errors_and_size_limit(void) {
    SourceBuffer sb;
    MiniError err;

    /* Missing file */
    ASSERT_TRUE(!source_load_file("nonexistent_file_xyz.ml", &sb, &err), "T6a missing file");
    ASSERT_TRUE(err.category == ERR_FILE, "T6a ERR_FILE");

    /* Oversized input (> 1 MiB) */
    size_t big_size = MINILANG_MAX_SOURCE_SIZE + 10;
    char *big_buf = (char *)malloc(big_size + 1);
    memset(big_buf, ' ', big_size);
    big_buf[big_size] = '\0';

    ASSERT_TRUE(!source_load_string("huge.ml", big_buf, &sb, &err), "T6b oversized input rejected");
    ASSERT_TRUE(err.category == ERR_FILE, "T6b ERR_FILE on size cap");
    free(big_buf);
}

int main(void) {
    test_keywords_and_case_sensitivity();
    test_numbers_and_adjacent_two_char_operators();
    test_comments_and_string_escapes();
    test_empty_file_and_line_lookup();
    test_lexical_errors_and_cleanup();
    test_file_errors_and_size_limit();

    printf("=== Student 1 Lexical & Source Test Summary ===\n");
    printf("Passed: %d / %d assertions\n", g_passed, g_total);

    if (g_passed != g_total) {
        return 1;
    }

    /* Quick visual sanity check of --tokens output format */
    SourceBuffer sb;
    MiniError err;
    TokenList list;
    if (source_load_string("sample.ml", "let x = 10;", &sb, &err) &&
        lexer_tokenize(&sb, &list, &err)) {
        printf("\nSample --tokens output:\n");
        token_list_print(&list, stdout);
        token_list_free(&list);
        source_free(&sb);
    }

    return 0;
}