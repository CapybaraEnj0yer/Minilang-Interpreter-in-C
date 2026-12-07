#ifndef MINILANG_PARSER_H
#define MINILANG_PARSER_H

#include "ast.h"

typedef struct TokenList TokenList;

#define MINILANG_MAX_NESTING_DEPTH 128

ASTNode *parse_tokens(TokenList *tokens);

#endif 