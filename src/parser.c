#include "parser.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


typedef enum {
    TOKEN_EOF,
    TOKEN_NUMBER,
    TOKEN_IDENTIFIER,
    TOKEN_STRING,
    TOKEN_LET,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_PRINT,
    TOKEN_ASSIGN,       /* = */
    TOKEN_PLUS,         /* + */
    TOKEN_MINUS,        /* - */
    TOKEN_STAR,         /* * */
    TOKEN_SLASH,        /* / */
    TOKEN_EQ,           /* == */
    TOKEN_NE,           /* != */
    TOKEN_LT,           /* < */
    TOKEN_LE,           /* <= */
    TOKEN_GT,           /* > */
    TOKEN_GE,           /* >= */
    TOKEN_AND,          /* && */
    TOKEN_OR,           /* || */
    TOKEN_NOT,          /* ! */
    TOKEN_LPAREN,       /* ( */
    TOKEN_RPAREN,       /* ) */
    TOKEN_LBRACE,       /* { */
    TOKEN_RBRACE,       /* } */
    TOKEN_COMMA,        /* , */
    TOKEN_SEMICOLON     /* ; */
} TokenType;

typedef struct {
    TokenType type;
    char *lexeme;
    double num_value;
    int line;
    int column;
} Token;

struct TokenList {
    Token *tokens;
    size_t count;
    size_t capacity;
};

typedef struct {
    TokenList *tokens;
    size_t current;
    int nesting_depth;
    int had_error;
} ParserContext;

static ASTNode *parse_expression(ParserContext *ctx);
static ASTNode *parse_logical_or(ParserContext *ctx);
static ASTNode *parse_logical_and(ParserContext *ctx);
static ASTNode *parse_equality(ParserContext *ctx);
static ASTNode *parse_comparison(ParserContext *ctx);
static ASTNode *parse_term(ParserContext *ctx);
static ASTNode *parse_factor(ParserContext *ctx);
static ASTNode *parse_unary(ParserContext *ctx);
static ASTNode *parse_primary(ParserContext *ctx);
static ASTNode *parse_statement(ParserContext *ctx);
static ASTNode *parse_block(ParserContext *ctx);

static Token *parser_peek(ParserContext *ctx) {
    if (!ctx->tokens || ctx->current >= ctx->tokens->count) {
        return NULL;
    }
    return &ctx->tokens->tokens[ctx->current];
}

static Token *parser_advance(ParserContext *ctx) {
    Token *tok = parser_peek(ctx);
    if (tok && tok->type != TOKEN_EOF) {
        ctx->current++;
    }
    return tok;
}

static int parser_check(ParserContext *ctx, TokenType type) {
    Token *tok = parser_peek(ctx);
    return tok && tok->type == type;
}

static int parser_match(ParserContext *ctx, TokenType type) {
    if (parser_check(ctx, type)) {
        parser_advance(ctx);
        return 1;
    }
    return 0;
}

static Token *parser_consume(ParserContext *ctx, TokenType type, const char *message) {
    if (parser_check(ctx, type)) {
        return parser_advance(ctx);
    }
    ctx->had_error = 1;
    Token *tok = parser_peek(ctx);
    fprintf(stderr, "Syntax Error at line %d, col %d: %s\n",
            tok ? tok->line : 0, tok ? tok->column : 0, message);
    return NULL;
}

static void parser_error(ParserContext *ctx, const char *message) {
    ctx->had_error = 1;
    Token *tok = parser_peek(ctx);
    fprintf(stderr, "Syntax Error at line %d, col %d: %s\n",
            tok ? tok->line : 0, tok ? tok->column : 0, message);
}


static ASTNode *parse_primary(ParserContext *ctx) {
    Token *tok = parser_peek(ctx);
    if (!tok) return NULL;

    if (parser_match(ctx, TOKEN_NUMBER)) {
        return ast_new_number(tok->num_value, tok->line, tok->column);
    }

    if (parser_match(ctx, TOKEN_IDENTIFIER)) {
        char *name = tok->lexeme ? tok->lexeme : "";
        return ast_new_var(name, tok->line, tok->column);
    }

    if (parser_match(ctx, TOKEN_LPAREN)) {
        if (ctx->nesting_depth >= MINILANG_MAX_NESTING_DEPTH) {
            parser_error(ctx, "Exceeded maximum expression nesting depth");
            return NULL;
        }
        ctx->nesting_depth++;

        ASTNode *expr = parse_expression(ctx);
        
        ctx->nesting_depth--;

        parser_consume(ctx, TOKEN_RPAREN, "Expected ')' after expression.");
        return expr;
    }

    ctx->had_error = 1;
    fprintf(stderr, "Syntax Error at line %d, col %d: Unexpected token in expression.\n",
            tok->line, tok->column);
    return NULL;
}

static ASTNode *parse_unary(ParserContext *ctx) {
    Token *tok = parser_peek(ctx);
    if (tok) {
        if (parser_match(ctx, TOKEN_NOT) || parser_match(ctx, TOKEN_MINUS) || parser_match(ctx, TOKEN_PLUS)) {
            if (ctx->nesting_depth >= MINILANG_MAX_NESTING_DEPTH) {
                parser_error(ctx, "Exceeded maximum expression nesting depth");
                return NULL;
            }
            ctx->nesting_depth++;

            ASTNode *operand = parse_unary(ctx);

            ctx->nesting_depth--;

            ASTUnaryOp op_type = AST_UNARY_NOT;
            if (tok->type == TOKEN_MINUS) op_type = AST_UNARY_MINUS;
            else if (tok->type == TOKEN_PLUS) op_type = AST_UNARY_PLUS;

            return ast_new_unary(op_type, operand, tok->line, tok->column);
        }
    }
    return parse_primary(ctx);
}

static ASTNode *parse_factor(ParserContext *ctx) {
    ASTNode *left = parse_unary(ctx);
    while (1) {
        Token *tok = parser_peek(ctx);
        if (!tok) break;
        int line = tok->line;
        int col = tok->column;

        if (parser_match(ctx, TOKEN_STAR)) {
            ASTNode *right = parse_unary(ctx);
            left = ast_new_binary(AST_BIN_MUL, left, right, line, col);
        } else if (parser_match(ctx, TOKEN_SLASH)) {
            ASTNode *right = parse_unary(ctx);
            left = ast_new_binary(AST_BIN_DIV, left, right, line, col);
        } else {
            break;
        }
    }
    return left;
}

static ASTNode *parse_term(ParserContext *ctx) {
    ASTNode *left = parse_factor(ctx);
    while (1) {
        Token *tok = parser_peek(ctx);
        if (!tok) break;
        int line = tok->line;
        int col = tok->column;

        if (parser_match(ctx, TOKEN_PLUS)) {
            ASTNode *right = parse_factor(ctx);
            left = ast_new_binary(AST_BIN_ADD, left, right, line, col);
        } else if (parser_match(ctx, TOKEN_MINUS)) {
            ASTNode *right = parse_factor(ctx);
            left = ast_new_binary(AST_BIN_SUB, left, right, line, col);
        } else {
            break;
        }
    }
    return left;
}

static ASTNode *parse_comparison(ParserContext *ctx) {
    ASTNode *left = parse_term(ctx);
    while (1) {
        Token *tok = parser_peek(ctx);
        if (!tok) break;
        int line = tok->line;
        int col = tok->column;

        ASTBinaryOp op;
        if (parser_match(ctx, TOKEN_LT)) op = AST_BIN_LT;
        else if (parser_match(ctx, TOKEN_LE)) op = AST_BIN_LE;
        else if (parser_match(ctx, TOKEN_GT)) op = AST_BIN_GT;
        else if (parser_match(ctx, TOKEN_GE)) op = AST_BIN_GE;
        else break;

        ASTNode *right = parse_term(ctx);
        left = ast_new_binary(op, left, right, line, col);
    }
    return left;
}

static ASTNode *parse_equality(ParserContext *ctx) {
    ASTNode *left = parse_comparison(ctx);
    while (1) {
        Token *tok = parser_peek(ctx);
        if (!tok) break;
        int line = tok->line;
        int col = tok->column;

        ASTBinaryOp op;
        if (parser_match(ctx, TOKEN_EQ)) op = AST_BIN_EQ;
        else if (parser_match(ctx, TOKEN_NE)) op = AST_BIN_NE;
        else break;

        ASTNode *right = parse_comparison(ctx);
        left = ast_new_binary(op, left, right, line, col);
    }
    return left;
}

static ASTNode *parse_logical_and(ParserContext *ctx) {
    ASTNode *left = parse_equality(ctx);
    while (1) {
        Token *tok = parser_peek(ctx);
        if (!tok) break;
        int line = tok->line;
        int col = tok->column;

        if (parser_match(ctx, TOKEN_AND)) {
            ASTNode *right = parse_equality(ctx);
            left = ast_new_binary(AST_BIN_AND, left, right, line, col);
        } else {
            break;
        }
    }
    return left;
}

static ASTNode *parse_logical_or(ParserContext *ctx) {
    ASTNode *left = parse_logical_and(ctx);
    while (1) {
        Token *tok = parser_peek(ctx);
        if (!tok) break;
        int line = tok->line;
        int col = tok->column;

        if (parser_match(ctx, TOKEN_OR)) {
            ASTNode *right = parse_logical_and(ctx);
            left = ast_new_binary(AST_BIN_OR, left, right, line, col);
        } else {
            break;
        }
    }
    return left;
}

static ASTNode *parse_expression(ParserContext *ctx) {
    return parse_logical_or(ctx);
}

static ASTNode *parse_block(ParserContext *ctx) {
    Token *tok = parser_peek(ctx);
    if (!tok) return NULL;
    int line = tok->line;
    int col = tok->column;

    if (!parser_consume(ctx, TOKEN_LBRACE, "Expected '{' to start block.")) {
        return NULL;
    }

    ctx->nesting_depth++;
    if (ctx->nesting_depth > MINILANG_MAX_NESTING_DEPTH) {
        ctx->had_error = 1;
        fprintf(stderr, "Resource Error at line %d, col %d: Maximum nesting depth exceeded (%d).\n",
                line, col, MINILANG_MAX_NESTING_DEPTH);
        ctx->nesting_depth--;
        return NULL;
    }

    ASTNode *block_node = ast_new_block(line, col);

    while (!parser_check(ctx, TOKEN_RBRACE) && !parser_check(ctx, TOKEN_EOF)) {
        if (ctx->had_error) {
            break; 
        }

        ASTNode *stmt = parse_statement(ctx);
        if (stmt) {
            if (ast_block_add_stmt(block_node, stmt) == -1) {
                ast_free(stmt);
            }
        } else {
            if (!ctx->had_error) {
                parser_advance(ctx); 
            }
        }
    }

    parser_consume(ctx, TOKEN_RBRACE, "Expected '}' to end block.");
    ctx->nesting_depth--;

    return block_node;
}

static ASTNode *parse_statement(ParserContext *ctx) {
    Token *tok = parser_peek(ctx);
    if (!tok) return NULL;

    if (parser_check(ctx, TOKEN_LBRACE)) {
        return parse_block(ctx);
    }

    if (parser_match(ctx, TOKEN_LET)) {
        int line = tok->line;
        int col = tok->column;
        Token *name_tok = parser_consume(ctx, TOKEN_IDENTIFIER, "Expected variable name after 'let'.");
        if (!name_tok) return NULL;
        char *name = name_tok->lexeme ? name_tok->lexeme : "";

        parser_consume(ctx, TOKEN_ASSIGN, "Expected '=' in variable declaration.");
        ASTNode *init = parse_expression(ctx);
        parser_consume(ctx, TOKEN_SEMICOLON, "Expected ';' after variable declaration.");

        return ast_new_let(name, init, line, col);
    }

    if (parser_match(ctx, TOKEN_PRINT)) {
        int line = tok->line;
        int col = tok->column;
        parser_consume(ctx, TOKEN_LPAREN, "Expected '(' after 'print'.");
        ASTNode *print_node = ast_new_print(line, col);

        if (parser_check(ctx, TOKEN_RPAREN)) {
            parser_error(ctx, "Expected expression or string literal after 'print('");
        } else {
            do {
                Token *next_tok = parser_peek(ctx);
                if (next_tok && next_tok->type == TOKEN_STRING) {
                    parser_advance(ctx);
                    ast_print_add_string(print_node, next_tok->lexeme ? next_tok->lexeme : "", next_tok->line, next_tok->column);
                } else {
                    ASTNode *expr = parse_expression(ctx);
                    if (expr) {
                        if (ast_print_add_expr(print_node, expr, expr->line, expr->col) == -1) {
                            ast_free(expr);
                        }
                    }
                }
            } while (parser_match(ctx, TOKEN_COMMA));
            
            parser_consume(ctx, TOKEN_RPAREN, "Expected ')' after print arguments");
        }

        parser_consume(ctx, TOKEN_SEMICOLON, "Expected ';' after print statement.");
        return print_node;
    }

    if (parser_match(ctx, TOKEN_IF)) {
        int line = tok->line;
        int col = tok->column;
        parser_consume(ctx, TOKEN_LPAREN, "Expected '(' after 'if'.");
        ASTNode *cond = parse_expression(ctx);
        parser_consume(ctx, TOKEN_RPAREN, "Expected ')' after if condition.");

        ASTNode *then_branch = parse_block(ctx);
        ASTNode *else_branch = NULL;

        if (parser_match(ctx, TOKEN_ELSE)) {
            else_branch = parse_block(ctx);
        }

        return ast_new_if(cond, then_branch, else_branch, line, col);
    }

    if (parser_match(ctx, TOKEN_WHILE)) {
        int line = tok->line;
        int col = tok->column;
        parser_consume(ctx, TOKEN_LPAREN, "Expected '(' after 'while'.");
        ASTNode *cond = parse_expression(ctx);
        parser_consume(ctx, TOKEN_RPAREN, "Expected ')' after while condition.");

        ASTNode *body = parse_block(ctx);
        return ast_new_while(cond, body, line, col);
    }

    if (parser_check(ctx, TOKEN_IDENTIFIER)) {
        Token *id_tok = parser_peek(ctx);
        if (ctx->tokens && ctx->current + 1 < ctx->tokens->count &&
            ctx->tokens->tokens[ctx->current + 1].type == TOKEN_ASSIGN) {
            char *name = id_tok->lexeme ? id_tok->lexeme : "";
            int line = id_tok->line;
            int col = id_tok->column;
            parser_advance(ctx); 
            parser_advance(ctx); 

            ASTNode *val = parse_expression(ctx);
            parser_consume(ctx, TOKEN_SEMICOLON, "Expected ';' after assignment.");
            return ast_new_assign(name, val, line, col);
        }
    }

    Token *err_tok = parser_peek(ctx);
    ctx->had_error = 1;
    if (err_tok) {
        fprintf(stderr, "Syntax Error at line %d, col %d: Invalid statement start.\n",
                err_tok->line, err_tok->column);
    }
    return NULL;
}

ASTNode *parse_tokens(TokenList *tokens) {
    if (!tokens) return NULL;

    ParserContext ctx;
    ctx.tokens = tokens;
    ctx.current = 0;
    ctx.nesting_depth = 0;
    ctx.had_error = 0;

    Token *tok = parser_peek(&ctx);
    if (!tok) return NULL;

    ASTNode *prog = ast_new_program(tok->line, tok->column);

    while (!parser_check(&ctx, TOKEN_EOF)) {
        if (ctx.had_error) {
            break; 
        }

        ASTNode *stmt = parse_statement(&ctx);
        if (stmt) {
            if (ast_program_add_stmt(prog, stmt) == -1) {
                ast_free(stmt);
            }
        } else {
            if (!ctx.had_error) {
                ctx.had_error = 1;
                parser_advance(&ctx);
            } else {
                break;
            }
        }
    }

    if (ctx.had_error) {
        ast_free(prog);
        return NULL;
    }

    return prog;
}