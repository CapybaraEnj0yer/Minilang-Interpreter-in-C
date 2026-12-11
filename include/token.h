#ifndef MINILANG_TOKEN_H
#define MINILANG_TOKEN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef enum {
    /* Keywords */
    TOK_LET = 0,
    TOK_IF,
    TOK_ELSE,
    TOK_WHILE,
    TOK_PRINT,

    /* Identifiers & Literals */
    TOK_IDENTIFIER,
    TOK_NUMBER,
    TOK_STRING,

    /* Arithmetic Operators */
    TOK_PLUS,           /* + */
    TOK_MINUS,          /* - */
    TOK_STAR,           /* * */
    TOK_SLASH,          /* / */

    /* Assignment & Comparison Operators */
    TOK_ASSIGN,         /* = */
    TOK_EQ,             /* == */
    TOK_NEQ,            /* != */
    TOK_LT,             /* < */
    TOK_LTE,            /* <= */
    TOK_GT,             /* > */
    TOK_GTE,            /* >= */

    /* Logical Operators */
    TOK_AND,            /* && */
    TOK_OR,             /* || */
    TOK_NOT,            /* ! */

    /* Delimiters & Punctuation */
    TOK_LPAREN,         /* ( */
    TOK_RPAREN,         /* ) */
    TOK_LBRACE,         /* { */
    TOK_RBRACE,         /* } */
    TOK_COMMA,          /* , */
    TOK_SEMICOLON,      /* ; */

    /* End of File */
    TOK_EOF
} TokenType;

typedef struct {
    TokenType type;
    size_t line;        /* 1-based line number where token begins */
    size_t column;      /* 1-based column number where token begins */
    char *lexeme;       /* Heap-allocated raw or unescaped string representation */
    double number_val;  /* Parsed numeric value when type == TOK_NUMBER; 0.0 otherwise */
} Token;

typedef struct {
    Token *items;       /* Dynamic array of tokens */
    size_t count;       /* Number of populated tokens */
    size_t capacity;    /* Allocated capacity */
} TokenList;

/* Initializes an empty TokenList. */
void token_list_init(TokenList *list);

/*
 * Appends a token to the list, taking ownership of `lexeme` (which must be heap-allocated
 * or NULL). Returns false on allocation failure (and frees `lexeme` so nothing leaks).
 */
bool token_list_append(TokenList *list, TokenType type, size_t line, size_t column,
                       char *lexeme, double number_val);

/* Releases all heap-allocated lexemes and the internal token array. */
void token_list_free(TokenList *list);

/* Returns the canonical uppercase token type name (e.g., "LET", "IDENTIFIER", "EOF"). */
const char *token_type_name(TokenType type);

/* Prints the formatted --tokens table (Line, Column, Type, Value) to `out`. */
void token_list_print(const TokenList *list, FILE *out);

#endif /* MINILANG_TOKEN_H */