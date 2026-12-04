#ifndef MINILANG_AST_H
#define MINILANG_AST_H

#include <stddef.h>
#include <stdio.h>

typedef enum {
    AST_PROGRAM,
    AST_BLOCK,
    AST_LET_DECL,
    AST_ASSIGN,
    AST_PRINT_STMT,
    AST_IF_STMT,
    AST_WHILE_STMT,
    AST_UNARY_EXPR,
    AST_BINARY_EXPR,
    AST_NUMBER_EXPR,
    AST_VAR_EXPR
} ASTNodeType;

typedef enum {
    AST_UNARY_PLUS,
    AST_UNARY_MINUS,
    AST_UNARY_NOT
} ASTUnaryOp;

typedef enum {
    AST_BIN_ADD,
    AST_BIN_SUB,
    AST_BIN_MUL,
    AST_BIN_DIV,
    AST_BIN_LT,
    AST_BIN_LE,
    AST_BIN_GT,
    AST_BIN_GE,
    AST_BIN_EQ,
    AST_BIN_NE,
    AST_BIN_AND,
    AST_BIN_OR
} ASTBinaryOp;

typedef struct ASTNode ASTNode;

typedef struct {
    int is_string;
    char *str_literal;
    ASTNode *expr;
    int line;
    int col;
} ASTPrintItem;

struct ASTNode {
    ASTNodeType type;
    int line;
    int col;

    union {
        struct {
            ASTNode **items;
            size_t count;
            size_t capacity;
        } program;

        struct {
            ASTNode **stmts;
            size_t count;
            size_t capacity;
        } block;

        struct {
            char *name;
            ASTNode *init;
        } let_decl;

        struct {
            char *name;
            ASTNode *value;
        } assign;

        struct {
            ASTPrintItem *items;
            size_t count;
            size_t capacity;
        } print_stmt;

        struct {
            ASTNode *condition;
            ASTNode *then_branch;
            ASTNode *else_branch;
        } if_stmt;

        struct {
            ASTNode *condition;
            ASTNode *body;
        } while_stmt;

        struct {
            ASTUnaryOp op;
            ASTNode *operand;
        } unary_expr;

        struct {
            ASTBinaryOp op;
            ASTNode *left;
            ASTNode *right;
        } binary_expr;

        struct {
            double value;
        } number_expr;

        struct {
            char *name;
        } var_expr;
    } as;
};

ASTNode *ast_new_program(int line, int col);
ASTNode *ast_new_block(int line, int col);
ASTNode *ast_new_let(const char *name, ASTNode *init, int line, int col);
ASTNode *ast_new_assign(const char *name, ASTNode *value, int line, int col);
ASTNode *ast_new_print(int line, int col);
ASTNode *ast_new_if(ASTNode *condition, ASTNode *then_branch, ASTNode *else_branch, int line, int col);
ASTNode *ast_new_while(ASTNode *condition, ASTNode *body, int line, int col);
ASTNode *ast_new_unary(ASTUnaryOp op, ASTNode *operand, int line, int col);
ASTNode *ast_new_binary(ASTBinaryOp op, ASTNode *left, ASTNode *right, int line, int col);
ASTNode *ast_new_number(double value, int line, int col);
ASTNode *ast_new_var(const char *name, int line, int col);


int ast_program_add_stmt(ASTNode *program, ASTNode *stmt);
int ast_block_add_stmt(ASTNode *block, ASTNode *stmt);
int ast_print_add_expr(ASTNode *print_node, ASTNode *expr, int line, int col);
int ast_print_add_string(ASTNode *print_node, const char *str_literal, int line, int col);

void ast_free(ASTNode *node);
void ast_print(const ASTNode *node, FILE *out, int indent);

#endif 