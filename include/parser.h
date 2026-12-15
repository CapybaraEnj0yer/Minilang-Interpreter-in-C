#ifndef MINILANG_PARSER_H
#define MINILANG_PARSER_H

#include "ast.h"
#include "token.h"

#define MINILANG_MAX_NESTING_DEPTH 128

ASTNode *parse_tokens(TokenList *tokens);

#endif 