#ifndef MINILANG_LEXER_H
#define MINILANG_LEXER_H

#include <stdbool.h>
#include "error.h"
#include "source.h"
#include "token.h"

/*
 * Tokenizes the entire `source` buffer into `out_tokens`.
 * - Always terminates `out_tokens` with a TOK_EOF token on success.
 * - On any lexical error, frees any partially allocated tokens in `out_tokens`,
 *   populates `err` with category ERR_LEXICAL and exact 1-based line/column,
 *   and returns false.
 */
bool lexer_tokenize(const SourceBuffer *source, TokenList *out_tokens, MiniError *err);

#endif /* MINILANG_LEXER_H */