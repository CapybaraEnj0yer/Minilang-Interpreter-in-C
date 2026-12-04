#include "ast.h"

#include <stdlib.h>
#include <string.h>

static char *ast_strdup(const char *s) {
    if (!s) {
        return NULL;
    }
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy) {
        memcpy(copy, s, len);
    }
    return copy;
}

static ASTNode *ast_alloc_node(ASTNodeType type, int line, int col) {
    ASTNode *node = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (!node) {
        return NULL;
    }
    node->type = type;
    node->line = line;
    node->col = col;
    return node;
}

ASTNode *ast_new_program(int line, int col) {
    return ast_alloc_node(AST_PROGRAM, line, col);
}

ASTNode *ast_new_block(int line, int col) {
    return ast_alloc_node(AST_BLOCK, line, col);
}

ASTNode *ast_new_let(const char *name, ASTNode *init, int line, int col) {
    if (!name || !init) {
        ast_free(init);
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_LET_DECL, line, col);
    if (!node) {
        ast_free(init);
        return NULL;
    }
    node->as.let_decl.name = ast_strdup(name);
    if (!node->as.let_decl.name) {
        free(node);
        ast_free(init);
        return NULL;
    }
    node->as.let_decl.init = init;
    return node;
}

ASTNode *ast_new_assign(const char *name, ASTNode *value, int line, int col) {
    if (!name || !value) {
        ast_free(value);
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_ASSIGN, line, col);
    if (!node) {
        ast_free(value);
        return NULL;
    }
    node->as.assign.name = ast_strdup(name);
    if (!node->as.assign.name) {
        free(node);
        ast_free(value);
        return NULL;
    }
    node->as.assign.value = value;
    return node;
}

ASTNode *ast_new_print(int line, int col) {
    return ast_alloc_node(AST_PRINT_STMT, line, col);
}

ASTNode *ast_new_if(ASTNode *condition, ASTNode *then_branch, ASTNode *else_branch, int line, int col) {
    if (!condition || !then_branch) {
        ast_free(condition);
        ast_free(then_branch);
        ast_free(else_branch);
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_IF_STMT, line, col);
    if (!node) {
        ast_free(condition);
        ast_free(then_branch);
        ast_free(else_branch);
        return NULL;
    }
    node->as.if_stmt.condition = condition;
    node->as.if_stmt.then_branch = then_branch;
    node->as.if_stmt.else_branch = else_branch;
    return node;
}

ASTNode *ast_new_while(ASTNode *condition, ASTNode *body, int line, int col) {
    if (!condition || !body) {
        ast_free(condition);
        ast_free(body);
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_WHILE_STMT, line, col);
    if (!node) {
        ast_free(condition);
        ast_free(body);
        return NULL;
    }
    node->as.while_stmt.condition = condition;
    node->as.while_stmt.body = body;
    return node;
}

ASTNode *ast_new_unary(ASTUnaryOp op, ASTNode *operand, int line, int col) {
    if (!operand) {
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_UNARY_EXPR, line, col);
    if (!node) {
        ast_free(operand);
        return NULL;
    }
    node->as.unary_expr.op = op;
    node->as.unary_expr.operand = operand;
    return node;
}

ASTNode *ast_new_binary(ASTBinaryOp op, ASTNode *left, ASTNode *right, int line, int col) {
    if (!left || !right) {
        ast_free(left);
        ast_free(right);
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_BINARY_EXPR, line, col);
    if (!node) {
        ast_free(left);
        ast_free(right);
        return NULL;
    }
    node->as.binary_expr.op = op;
    node->as.binary_expr.left = left;
    node->as.binary_expr.right = right;
    return node;
}

ASTNode *ast_new_number(double value, int line, int col) {
    ASTNode *node = ast_alloc_node(AST_NUMBER_EXPR, line, col);
    if (!node) {
        return NULL;
    }
    node->as.number_expr.value = value;
    return node;
}

ASTNode *ast_new_var(const char *name, int line, int col) {
    if (!name) {
        return NULL;
    }
    ASTNode *node = ast_alloc_node(AST_VAR_EXPR, line, col);
    if (!node) {
        return NULL;
    }
    node->as.var_expr.name = ast_strdup(name);
    if (!node->as.var_expr.name) {
        free(node);
        return NULL;
    }
    return node;
}

static int append_node_ptr(ASTNode ***arr, size_t *count, size_t *capacity, ASTNode *item) {
    if (*count >= *capacity) {
        size_t new_cap = (*capacity == 0) ? 8 : (*capacity * 2);
        ASTNode **new_arr = (ASTNode **)realloc(*arr, new_cap * sizeof(ASTNode *));
        if (!new_arr) {
            return -1;
        }
        *arr = new_arr;
        *capacity = new_cap;
    }
    (*arr)[(*count)++] = item;
    return 0;
}

int ast_program_add_stmt(ASTNode *program, ASTNode *stmt) {
    if (!program || program->type != AST_PROGRAM || !stmt) {
        return -1;
    }
    return append_node_ptr(&program->as.program.items,
                           &program->as.program.count,
                           &program->as.program.capacity,
                           stmt);
}

int ast_block_add_stmt(ASTNode *block, ASTNode *stmt) {
    if (!block || block->type != AST_BLOCK || !stmt) {
        return -1;
    }
    return append_node_ptr(&block->as.block.stmts,
                           &block->as.block.count,
                           &block->as.block.capacity,
                           stmt);
}

static int ensure_print_capacity(ASTNode *print_node) {
    if (print_node->as.print_stmt.count >= print_node->as.print_stmt.capacity) {
        size_t new_cap = (print_node->as.print_stmt.capacity == 0)
                             ? 4
                             : (print_node->as.print_stmt.capacity * 2);
        ASTPrintItem *new_arr = (ASTPrintItem *)realloc(
            print_node->as.print_stmt.items, new_cap * sizeof(ASTPrintItem));
        if (!new_arr) {
            return -1;
        }
        print_node->as.print_stmt.items = new_arr;
        print_node->as.print_stmt.capacity = new_cap;
    }
    return 0;
}

int ast_print_add_expr(ASTNode *print_node, ASTNode *expr, int line, int col) {
    if (!print_node || print_node->type != AST_PRINT_STMT || !expr) {
        return -1;
    }
    if (ensure_print_capacity(print_node) != 0) {
        return -1;
    }
    ASTPrintItem *slot = &print_node->as.print_stmt.items[print_node->as.print_stmt.count++];
    slot->is_string = 0;
    slot->str_literal = NULL;
    slot->expr = expr;
    slot->line = line;
    slot->col = col;
    return 0;
}

int ast_print_add_string(ASTNode *print_node, const char *str_literal, int line, int col) {
    if (!print_node || print_node->type != AST_PRINT_STMT || !str_literal) {
        return -1;
    }
    if (ensure_print_capacity(print_node) != 0) {
        return -1;
    }
    char *copy = ast_strdup(str_literal);
    if (!copy) {
        return -1;
    }
    ASTPrintItem *slot = &print_node->as.print_stmt.items[print_node->as.print_stmt.count++];
    slot->is_string = 1;
    slot->str_literal = copy;
    slot->expr = NULL;
    slot->line = line;
    slot->col = col;
    return 0;
}

void ast_free(ASTNode *node) {
    if (!node) {
        return;
    }
    switch (node->type) {
        case AST_PROGRAM:
            for (size_t i = 0; i < node->as.program.count; i++) {
                ast_free(node->as.program.items[i]);
            }
            free(node->as.program.items);
            break;

        case AST_BLOCK:
            for (size_t i = 0; i < node->as.block.count; i++) {
                ast_free(node->as.block.stmts[i]);
            }
            free(node->as.block.stmts);
            break;

        case AST_LET_DECL:
            free(node->as.let_decl.name);
            ast_free(node->as.let_decl.init);
            break;

        case AST_ASSIGN:
            free(node->as.assign.name);
            ast_free(node->as.assign.value);
            break;

        case AST_PRINT_STMT:
            for (size_t i = 0; i < node->as.print_stmt.count; i++) {
                if (node->as.print_stmt.items[i].is_string) {
                    free(node->as.print_stmt.items[i].str_literal);
                } else {
                    ast_free(node->as.print_stmt.items[i].expr);
                }
            }
            free(node->as.print_stmt.items);
            break;

        case AST_IF_STMT:
            ast_free(node->as.if_stmt.condition);
            ast_free(node->as.if_stmt.then_branch);
            ast_free(node->as.if_stmt.else_branch);
            break;

        case AST_WHILE_STMT:
            ast_free(node->as.while_stmt.condition);
            ast_free(node->as.while_stmt.body);
            break;

        case AST_UNARY_EXPR:
            ast_free(node->as.unary_expr.operand);
            break;

        case AST_BINARY_EXPR:
            ast_free(node->as.binary_expr.left);
            ast_free(node->as.binary_expr.right);
            break;

        case AST_NUMBER_EXPR:
            break;

        case AST_VAR_EXPR:
            free(node->as.var_expr.name);
            break;
    }
    free(node);
}

static void print_indent(FILE *out, int indent) {
    for (int i = 0; i < indent; i++) {
        fputs("  ", out);
    }
}

static const char *unary_op_str(ASTUnaryOp op) {
    switch (op) {
        case AST_UNARY_PLUS:  return "+";
        case AST_UNARY_MINUS: return "-";
        case AST_UNARY_NOT:   return "!";
    }
    return "?";
}

static const char *binary_op_str(ASTBinaryOp op) {
    switch (op) {
        case AST_BIN_ADD: return "+";
        case AST_BIN_SUB: return "-";
        case AST_BIN_MUL: return "*";
        case AST_BIN_DIV: return "/";
        case AST_BIN_LT:  return "<";
        case AST_BIN_LE:  return "<=";
        case AST_BIN_GT:  return ">";
        case AST_BIN_GE:  return ">=";
        case AST_BIN_EQ:  return "==";
        case AST_BIN_NE:  return "!=";
        case AST_BIN_AND: return "&&";
        case AST_BIN_OR:  return "||";
    }
    return "?";
}

void ast_print(const ASTNode *node, FILE *out, int indent) {
    if (!out) {
        out = stdout;
    }
    if (!node) {
        print_indent(out, indent);
        fprintf(out, "<null>\n");
        return;
    }

    print_indent(out, indent);
    switch (node->type) {
        case AST_PROGRAM:
            fprintf(out, "Program (%d:%d)\n", node->line, node->col);
            for (size_t i = 0; i < node->as.program.count; i++) {
                ast_print(node->as.program.items[i], out, indent + 1);
            }
            break;

        case AST_BLOCK:
            fprintf(out, "Block (%d:%d)\n", node->line, node->col);
            for (size_t i = 0; i < node->as.block.count; i++) {
                ast_print(node->as.block.stmts[i], out, indent + 1);
            }
            break;

        case AST_LET_DECL:
            fprintf(out, "LetDecl name=\"%s\" (%d:%d)\n",
                    node->as.let_decl.name, node->line, node->col);
            ast_print(node->as.let_decl.init, out, indent + 1);
            break;

        case AST_ASSIGN:
            fprintf(out, "Assign name=\"%s\" (%d:%d)\n",
                    node->as.assign.name, node->line, node->col);
            ast_print(node->as.assign.value, out, indent + 1);
            break;

        case AST_PRINT_STMT:
            fprintf(out, "PrintStmt (%d:%d)\n", node->line, node->col);
            for (size_t i = 0; i < node->as.print_stmt.count; i++) {
                const ASTPrintItem *item = &node->as.print_stmt.items[i];
                if (item->is_string) {
                    print_indent(out, indent + 1);
                    fprintf(out, "StringLiteral \"%s\" (%d:%d)\n",
                            item->str_literal, item->line, item->col);
                } else {
                    ast_print(item->expr, out, indent + 1);
                }
            }
            break;

        case AST_IF_STMT:
            fprintf(out, "IfStmt (%d:%d)\n", node->line, node->col);
            print_indent(out, indent + 1);
            fprintf(out, "Condition:\n");
            ast_print(node->as.if_stmt.condition, out, indent + 2);
            print_indent(out, indent + 1);
            fprintf(out, "Then:\n");
            ast_print(node->as.if_stmt.then_branch, out, indent + 2);
            if (node->as.if_stmt.else_branch) {
                print_indent(out, indent + 1);
                fprintf(out, "Else:\n");
                ast_print(node->as.if_stmt.else_branch, out, indent + 2);
            }
            break;

        case AST_WHILE_STMT:
            fprintf(out, "WhileStmt (%d:%d)\n", node->line, node->col);
            print_indent(out, indent + 1);
            fprintf(out, "Condition:\n");
            ast_print(node->as.while_stmt.condition, out, indent + 2);
            print_indent(out, indent + 1);
            fprintf(out, "Body:\n");
            ast_print(node->as.while_stmt.body, out, indent + 2);
            break;

        case AST_UNARY_EXPR:
            fprintf(out, "UnaryExpr op=\"%s\" (%d:%d)\n",
                    unary_op_str(node->as.unary_expr.op), node->line, node->col);
            ast_print(node->as.unary_expr.operand, out, indent + 1);
            break;

        case AST_BINARY_EXPR:
            fprintf(out, "BinaryExpr op=\"%s\" (%d:%d)\n",
                    binary_op_str(node->as.binary_expr.op), node->line, node->col);
            ast_print(node->as.binary_expr.left, out, indent + 1);
            ast_print(node->as.binary_expr.right, out, indent + 1);
            break;

        case AST_NUMBER_EXPR:
            fprintf(out, "NumberLiteral %.15g (%d:%d)\n",
                    node->as.number_expr.value, node->line, node->col);
            break;

        case AST_VAR_EXPR:
            fprintf(out, "VarExpr name=\"%s\" (%d:%d)\n",
                    node->as.var_expr.name, node->line, node->col);
            break;
    }
}