#ifndef MINILANG_ERROR_H
#define MINILANG_ERROR_H

#include <stddef.h>
#include <stdio.h>

struct SourceBuffer;

typedef enum {
    ERR_NONE = 0,
    ERR_FILE,
    ERR_LEXICAL,
    ERR_SYNTAX,
    ERR_RUNTIME,
    ERR_RESOURCE_LIMIT
} ErrorCategory;

typedef struct {
    ErrorCategory category;
    const char *filename;
    size_t line;
    size_t column;
    char message[256];
} MiniError;

/* Resets a MiniError structure to ERR_NONE. */
void error_init(MiniError *err);

/* Populates err with category, file name, 1-based line/column, and detail message. */
void error_set(MiniError *err, ErrorCategory category, const char *filename,
               size_t line, size_t column, const char *detail);

/* Populates err using a printf-style format string. */
void error_set_fmt(MiniError *err, ErrorCategory category, const char *filename,
                   size_t line, size_t column, const char *fmt, ...);

/* Returns the human-readable label for an ErrorCategory. */
const char *error_category_name(ErrorCategory category);

/*
 * Prints formatted error diagnostics to `out` (defaults to stderr if NULL):
 *   <file>:<line>:<col>: <Category>: <message>
 * Omits :<line>:<col> when line == 0. When `source` is non-NULL and line is valid,
 * prints the offending source line with a '^' caret aligned to column.
 * Does not take ownership of `source`.
 */
void error_print(const MiniError *err, const struct SourceBuffer *source, FILE *out);

#endif /* MINILANG_ERROR_H */
