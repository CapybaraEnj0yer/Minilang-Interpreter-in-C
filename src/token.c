#include "token.h"

#include <stdlib.h>
#include <string.h>

void token_list_init(TokenList *list) {
    if (!list) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

bool token_list_append(TokenList *list, TokenType type, size_t line, size_t column,
                       char *lexeme, double number_val) {
    if (!list) {
        free(lexeme);
        return false;
    }

    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 32 : list->capacity * 2;
        Token *grown = (Token *)realloc(list->items, new_cap * sizeof(Token));
        if (!grown) {
            free(lexeme);
            return false;
        }
        list->items = grown;
        list->capacity = new_cap;
    }

    Token *tok = &list->items[list->count++];
    tok->type = type;
    tok->line = line;
    tok->column = column;
    tok->lexeme = lexeme;
    tok->number_val = number_val;
    return true;
}

void token_list_free(TokenList *list) {
    if (!list) {
        return;
    }
    for (size_t i = 0; i < list->count; ++i) {
        free(list->items[i].lexeme);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

const char *token_type_name(TokenType type) {
    switch (type) {
        case TOK_LET:        return "LET";
        case TOK_IF:         return "IF";
        case TOK_ELSE:       return "ELSE";
        case TOK_WHILE:      return "WHILE";
        case TOK_PRINT:      return "PRINT";
        case TOK_IDENTIFIER: return "IDENTIFIER";
        case TOK_NUMBER:     return "NUMBER";
        case TOK_STRING:     return "STRING";
        case TOK_PLUS:       return "PLUS";
        case TOK_MINUS:      return "MINUS";
        case TOK_STAR:       return "STAR";
        case TOK_SLASH:      return "SLASH";
        case TOK_ASSIGN:     return "ASSIGN";
        case TOK_EQ:         return "EQ";
        case TOK_NEQ:        return "NEQ";
        case TOK_LT:         return "LT";
        case TOK_LTE:        return "LTE";
        case TOK_GT:         return "GT";
        case TOK_GTE:        return "GTE";
        case TOK_AND:        return "AND";
        case TOK_OR:         return "OR";
        case TOK_NOT:        return "NOT";
        case TOK_LPAREN:     return "LPAREN";
        case TOK_RPAREN:     return "RPAREN";
        case TOK_LBRACE:     return "LBRACE";
        case TOK_RBRACE:     return "RBRACE";
        case TOK_COMMA:      return "COMMA";
        case TOK_SEMICOLON:  return "SEMICOLON";
        case TOK_EOF:        return "EOF";
        default:             return "UNKNOWN";
    }
}

static void print_escaped_string(FILE *out, const char *s) {
    fputc('"', out);
    if (s) {
        for (const char *p = s; *p != '\0'; ++p) {
            switch (*p) {
                case '\n': fputs("\\n", out); break;
                case '\t': fputs("\\t", out); break;
                case '"':  fputs("\\\"", out); break;
                case '\\': fputs("\\\\", out); break;
                default:   fputc(*p, out); break;
            }
        }
    }
    fputc('"', out);
}

void token_list_print(const TokenList *list, FILE *out) {
    if (!list || !out) {
        return;
    }

    fprintf(out, "%-6s%-8s%-14s%s\n", "Line", "Column", "Type", "Value");
    for (size_t i = 0; i < list->count; ++i) {
        const Token *tok = &list->items[i];
        fprintf(out, "%-6zu%-8zu%-14s", tok->line, tok->column, token_type_name(tok->type));

        if (tok->type == TOK_EOF) {
            fputc('\n', out);
        } else if (tok->type == TOK_STRING) {
            print_escaped_string(out, tok->lexeme);
            fputc('\n', out);
        } else if (tok->type == TOK_NUMBER) {
            if (tok->lexeme) {
                fprintf(out, "%s\n", tok->lexeme);
            } else {
                fprintf(out, "%.15g\n", tok->number_val);
            }
        } else {
            fprintf(out, "%s\n", tok->lexeme ? tok->lexeme : "");
        }
    }
}