$errorHeader = @'
#ifndef MINILANG_ERROR_H
#define MINILANG_ERROR_H

#include <stddef.h>

typedef enum {
    ERR_NONE = 0,
    ERR_FILE,
    ERR_LEXICAL,
    ERR_SYNTAX,
    ERR_RUNTIME
} ErrorCategory;

typedef struct {
    ErrorCategory category;
    const char *filename;
    size_t line;
    size_t column;
    char message[256];
} MiniError;

void error_init(MiniError *err);
void error_set(MiniError *err, ErrorCategory category, const char *filename,
               size_t line, size_t column, const char *detail);
const char *error_category_name(ErrorCategory category);

#endif /* MINILANG_ERROR_H */
'@
[System.IO.File]::WriteAllText("$PWD\include\error.h", $errorHeader, (New-Object System.Text.UTF8Encoding $false))