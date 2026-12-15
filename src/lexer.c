#include "lexer.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const SourceBuffer *src;
    size_t pos;
    size_t line;
    size_t col;
} Scanner;

static void set_lex_error(MiniError *err, const Scanner *sc, size_t line, size_t col, const char *msg) {
    if (!err) {
        return;
    }
    err->category = ERR_LEXICAL;
    err->filename = (sc && sc->src && sc->src->filename) ? sc->src->filename : "<unknown>";
    err->line = line;
    err->column = col;
    snprintf(err->message, sizeof(err->message), "%s", msg);
}

static bool is_at_end(const Scanner *sc) {
    return sc->pos >= sc->src->length;
}

static char peek(const Scanner *sc) {
    if (is_at_end(sc)) {
        return '\0';
    }
    return sc->src->content[sc->pos];
}

static char peek_next(const Scanner *sc) {
    if (sc->pos + 1 >= sc->src->length) {
        return '\0';
    }
    return sc->src->content[sc->pos + 1];
}

static char advance(Scanner *sc) {
    char c = sc->src->content[sc->pos++];
    if (c == '\n') {
        sc->line++;
        sc->col = 1;
    } else {
        sc->col++;
    }
    return c;
}

static bool match_char(Scanner *sc, char expected) {
    if (is_at_end(sc) || sc->src->content[sc->pos] != expected) {
        return false;
    }
    advance(sc);
    return true;
}

static bool is_ident_start(char c) {
    unsigned char uc = (unsigned char)c;
    return (uc >= 'a' && uc <= 'z') || (uc >= 'A' && uc <= 'Z') || uc == '_';
}

static bool is_ident_continue(char c) {
    unsigned char uc = (unsigned char)c;
    return is_ident_start(c) || (uc >= '0' && uc <= '9');
}

static bool is_ascii_digit(char c) {
    return c >= '0' && c <= '9';
}

static char *slice_dup(const char *start, size_t len) {
    char *s = (char *)malloc(len + 1);
    if (!s) {
        return NULL;
    }
    memcpy(s, start, len);
    s[len] = '\0';
    return s;
}

static TokenType classify_keyword(const char *lexeme, size_t len) {
    if (len == 3 && memcmp(lexeme, "let", 3) == 0)   return TOK_LET;
    if (len == 2 && memcmp(lexeme, "if", 2) == 0)    return TOK_IF;
    if (len == 4 && memcmp(lexeme, "else", 4) == 0)  return TOK_ELSE;
    if (len == 5 && memcmp(lexeme, "while", 5) == 0) return TOK_WHILE;
    if (len == 5 && memcmp(lexeme, "print", 5) == 0) return TOK_PRINT;
    return TOK_IDENTIFIER;
}

static bool scan_identifier_or_keyword(Scanner *sc, TokenList *tokens, MiniError *err) {
    size_t start_pos = sc->pos;
    size_t start_line = sc->line;
    size_t start_col = sc->col;

    while (!is_at_end(sc) && is_ident_continue(peek(sc))) {
        advance(sc);
    }

    size_t len = sc->pos - start_pos;
    const char *raw = sc->src->content + start_pos;
    TokenType type = classify_keyword(raw, len);

    char *lexeme = slice_dup(raw, len);
    if (!lexeme) {
        set_lex_error(err, sc, start_line, start_col, "out of memory allocating identifier");
        return false;
    }

    if (!token_list_append(tokens, type, start_line, start_col, lexeme, 0.0)) {
        set_lex_error(err, sc, start_line, start_col, "out of memory appending token");
        return false;
    }
    return true;
}

static bool scan_number(Scanner *sc, TokenList *tokens, MiniError *err) {
    size_t start_pos = sc->pos;
    size_t start_line = sc->line;
    size_t start_col = sc->col;

    while (!is_at_end(sc) && is_ascii_digit(peek(sc))) {
        advance(sc);
    }

    /* Fractional part: '.' MUST be followed by at least one digit */
    if (peek(sc) == '.') {
        if (!is_ascii_digit(peek_next(sc))) {
            set_lex_error(err, sc, sc->line, sc->col,
                          "malformed number: decimal point must be followed by digits");
            return false;
        }
        advance(sc); /* consume '.' */
        while (!is_at_end(sc) && is_ascii_digit(peek(sc))) {
            advance(sc);
        }
    }

    /* Reject invalid trailing identifier characters like '2value' or '3.14abc' */
    if (!is_at_end(sc) && (is_ident_start(peek(sc)) || peek(sc) == '.')) {
        set_lex_error(err, sc, sc->line, sc->col,
                      "invalid numeric literal or identifier starting with a digit");
        return false;
    }

    size_t len = sc->pos - start_pos;
    char *lexeme = slice_dup(sc->src->content + start_pos, len);
    if (!lexeme) {
        set_lex_error(err, sc, start_line, start_col, "out of memory allocating number");
        return false;
    }

    errno = 0;
    char *endptr = NULL;
    double val = strtod(lexeme, &endptr);
    if (errno == ERANGE || !isfinite(val) || !endptr || *endptr != '\0') {
        free(lexeme);
        set_lex_error(err, sc, start_line, start_col,
                      "numeric literal out of supported finite double range");
        return false;
    }

    if (!token_list_append(tokens, TOK_NUMBER, start_line, start_col, lexeme, val)) {
        set_lex_error(err, sc, start_line, start_col, "out of memory appending number token");
        return false;
    }
    return true;
}

static bool scan_string(Scanner *sc, TokenList *tokens, MiniError *err) {
    size_t start_line = sc->line;
    size_t start_col = sc->col;

    advance(sc); /* consume opening '"' */

    size_t cap = 32;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) {
        set_lex_error(err, sc, start_line, start_col, "out of memory allocating string literal");
        return false;
    }

    while (!is_at_end(sc)) {
        char c = peek(sc);

        if (c == '"') {
            advance(sc); /* consume closing '"' */
            buf[len] = '\0';
            if (!token_list_append(tokens, TOK_STRING, start_line, start_col, buf, 0.0)) {
                set_lex_error(err, sc, start_line, start_col, "out of memory appending string token");
                return false;
            }
            return true;
        }

        if (c == '\n' || c == '\r') {
            free(buf);
            set_lex_error(err, sc, start_line, start_col, "unterminated string literal");
            return false;
        }

        char out_ch;
        if (c == '\\') {
            size_t esc_line = sc->line;
            size_t esc_col = sc->col;
            advance(sc); /* consume '\' */

            if (is_at_end(sc)) {
                free(buf);
                set_lex_error(err, sc, start_line, start_col, "unterminated string literal");
                return false;
            }

            char esc = advance(sc);
            switch (esc) {
                case 'n':  out_ch = '\n'; break;
                case 't':  out_ch = '\t'; break;
                case '"':  out_ch = '"';  break;
                case '\\': out_ch = '\\'; break;
                default: {
                    free(buf);
                    char msg[128];
                    if (esc == '\n' || esc == '\r') {
                        snprintf(msg, sizeof(msg), "unterminated string literal");
                        set_lex_error(err, sc, start_line, start_col, msg);
                    } else {
                        snprintf(msg, sizeof(msg), "unsupported escape sequence '\\%c'", esc);
                        set_lex_error(err, sc, esc_line, esc_col, msg);
                    }
                    return false;
                }
            }
        } else {
            out_ch = advance(sc);
        }

        if (len + 2 > cap) {
            size_t new_cap = cap * 2;
            char *grown = (char *)realloc(buf, new_cap);
            if (!grown) {
                free(buf);
                set_lex_error(err, sc, start_line, start_col, "out of memory growing string literal");
                return false;
            }
            buf = grown;
            cap = new_cap;
        }
        buf[len++] = out_ch;
    }

    free(buf);
    set_lex_error(err, sc, start_line, start_col, "unterminated string literal");
    return false;
}

static bool emit_simple(Scanner *sc, TokenList *tokens, TokenType type,
                        size_t line, size_t col, const char *lit, MiniError *err) {
    char *lexeme = slice_dup(lit, strlen(lit));
    if (!lexeme) {
        set_lex_error(err, sc, line, col, "out of memory allocating token lexeme");
        return false;
    }
    if (!token_list_append(tokens, type, line, col, lexeme, 0.0)) {
        set_lex_error(err, sc, line, col, "out of memory appending token");
        return false;
    }
    return true;
}

bool lexer_tokenize(const SourceBuffer *source, TokenList *out_tokens, MiniError *err) {
    if (!out_tokens) {
        return false;
    }
    token_list_init(out_tokens);

    if (!source || !source->content) {
        set_lex_error(err, NULL, 1, 1, "null source buffer passed to lexer");
        return false;
    }

    Scanner sc = {
        .src = source,
        .pos = 0,
        .line = 1,
        .col = 1
    };

    while (!is_at_end(&sc)) {
        char c = peek(&sc);

        /* Whitespace: spaces, tabs, carriage returns, newlines */
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance(&sc);
            continue;
        }

        /* Single-line comments: // until end of line or EOF */
        if (c == '/' && peek_next(&sc) == '/') {
            advance(&sc);
            advance(&sc);
            while (!is_at_end(&sc) && peek(&sc) != '\n') {
                advance(&sc);
            }
            continue;
        }

        /* Identifiers and keywords */
        if (is_ident_start(c)) {
            if (!scan_identifier_or_keyword(&sc, out_tokens, err)) {
                token_list_free(out_tokens);
                return false;
            }
            continue;
        }

        /* Numeric literals */
        if (is_ascii_digit(c)) {
            if (!scan_number(&sc, out_tokens, err)) {
                token_list_free(out_tokens);
                return false;
            }
            continue;
        }

        /* String literals */
        if (c == '"') {
            if (!scan_string(&sc, out_tokens, err)) {
                token_list_free(out_tokens);
                return false;
            }
            continue;
        }

        /* Operators and punctuation */
        size_t tok_line = sc.line;
        size_t tok_col = sc.col;
        advance(&sc);

        bool ok = true;
        switch (c) {
            case '+': ok = emit_simple(&sc, out_tokens, TOK_PLUS,      tok_line, tok_col, "+",  err); break;
            case '-': ok = emit_simple(&sc, out_tokens, TOK_MINUS,     tok_line, tok_col, "-",  err); break;
            case '*': ok = emit_simple(&sc, out_tokens, TOK_STAR,      tok_line, tok_col, "*",  err); break;
            case '/': ok = emit_simple(&sc, out_tokens, TOK_SLASH,     tok_line, tok_col, "/",  err); break;
            case '(': ok = emit_simple(&sc, out_tokens, TOK_LPAREN,    tok_line, tok_col, "(",  err); break;
            case ')': ok = emit_simple(&sc, out_tokens, TOK_RPAREN,    tok_line, tok_col, ")",  err); break;
            case '{': ok = emit_simple(&sc, out_tokens, TOK_LBRACE,    tok_line, tok_col, "{",  err); break;
            case '}': ok = emit_simple(&sc, out_tokens, TOK_RBRACE,    tok_line, tok_col, "}",  err); break;
            case ',': ok = emit_simple(&sc, out_tokens, TOK_COMMA,     tok_line, tok_col, ",",  err); break;
            case ';': ok = emit_simple(&sc, out_tokens, TOK_SEMICOLON, tok_line, tok_col, ";",  err); break;

            case '=':
                if (match_char(&sc, '=')) {
                    ok = emit_simple(&sc, out_tokens, TOK_EQ,     tok_line, tok_col, "==", err);
                } else {
                    ok = emit_simple(&sc, out_tokens, TOK_ASSIGN, tok_line, tok_col, "=",  err);
                }
                break;

            case '!':
                if (match_char(&sc, '=')) {
                    ok = emit_simple(&sc, out_tokens, TOK_NEQ, tok_line, tok_col, "!=", err);
                } else {
                    ok = emit_simple(&sc, out_tokens, TOK_NOT, tok_line, tok_col, "!",  err);
                }
                break;

            case '<':
                if (match_char(&sc, '=')) {
                    ok = emit_simple(&sc, out_tokens, TOK_LTE, tok_line, tok_col, "<=", err);
                } else {
                    ok = emit_simple(&sc, out_tokens, TOK_LT,  tok_line, tok_col, "<",  err);
                }
                break;

            case '>':
                if (match_char(&sc, '=')) {
                    ok = emit_simple(&sc, out_tokens, TOK_GTE, tok_line, tok_col, ">=", err);
                } else {
                    ok = emit_simple(&sc, out_tokens, TOK_GT,  tok_line, tok_col, ">",  err);
                }
                break;

            case '&':
                if (match_char(&sc, '&')) {
                    ok = emit_simple(&sc, out_tokens, TOK_AND, tok_line, tok_col, "&&", err);
                } else {
                    set_lex_error(err, &sc, tok_line, tok_col,
                                  "unexpected character '&' (did you mean '&&'?)");
                    ok = false;
                }
                break;

            case '|':
                if (match_char(&sc, '|')) {
                    ok = emit_simple(&sc, out_tokens, TOK_OR, tok_line, tok_col, "||", err);
                } else {
                    set_lex_error(err, &sc, tok_line, tok_col,
                                  "unexpected character '|' (did you mean '||'?)");
                    ok = false;
                }
                break;

            default: {
                char msg[128];
                if ((unsigned char)c >= 32 && (unsigned char)c <= 126) {
                    snprintf(msg, sizeof(msg), "invalid character '%c'", c);
                } else {
                    snprintf(msg, sizeof(msg), "invalid byte 0x%02X", (unsigned char)c);
                }
                set_lex_error(err, &sc, tok_line, tok_col, msg);
                ok = false;
                break;
            }
        }

        if (!ok) {
            token_list_free(out_tokens);
            return false;
        }
    }

    /* Always append EOF token at current end line/col */
    if (!token_list_append(out_tokens, TOK_EOF, sc.line, sc.col, NULL, 0.0)) {
        set_lex_error(err, &sc, sc.line, sc.col, "out of memory appending EOF token");
        token_list_free(out_tokens);
        return false;
    }

    return true;
}