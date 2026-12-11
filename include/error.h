#ifndef MINILANG_ERROR_H
#define MINILANG_ERROR_H

#include <stddef.h>

typedef enum {
    ERR_NONE = 0,
    ERR_FILE,
    ERR_LEXICAL,
    ERR_SYNTAX,
    ERR_RUNTIME,
    ERR_RESOURCE
} ErrorCategory;

typedef struct {
    ErrorCategory category;
    const char *filename;
    size_t line;      /* 1-based; 0 if unavailable (e.g., missing file) */
    size_t column;    /* 1-based; 0 if unavailable */
    char message[256];
} MiniError;

/* Returns human-readable category name ("File error", "Lexical error", etc.) */
const char *error_category_name(ErrorCategory category);

#endif /* MINILANG_ERROR_H */