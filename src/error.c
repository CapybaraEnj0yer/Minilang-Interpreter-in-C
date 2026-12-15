/*
 * Module: error
 * Lead Owner: Student 3 (Shared utility)
 * Reviewer:   Student 1
 *
 * Implements standardized file:line:col error formatting and source-line
 * caret display declared in include/error.h.
 */

#include "error.h"
#include "source.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

void error_init(MiniError *err) {
    if (!err) {
        return;
    }
    err->category = ERR_NONE;
    err->filename = NULL;
    err->line = 0;
    err->column = 0;
    err->message[0] = '\0';
}

void error_set(MiniError *err, ErrorCategory category, const char *filename,
               size_t line, size_t column, const char *detail) {
    if (!err) {
        return;
    }
    err->category = category;
    err->filename = (filename && filename[0] != '\0') ? filename : "<unknown>";
    err->line = line;
    err->column = column;
    snprintf(err->message, sizeof(err->message), "%s", detail ? detail : "");
}

void error_set_fmt(MiniError *err, ErrorCategory category, const char *filename,
                   size_t line, size_t column, const char *fmt, ...) {
    if (!err) {
        return;
    }
    err->category = category;
    err->filename = (filename && filename[0] != '\0') ? filename : "<unknown>";
    err->line = line;
    err->column = column;

    if (!fmt) {
        err->message[0] = '\0';
        return;
    }

    va_list args;
    va_start(args, fmt);
    vsnprintf(err->message, sizeof(err->message), fmt, args);
    va_end(args);
}

const char *error_category_name(ErrorCategory category) {
    switch (category) {
        case ERR_NONE:           return "None";
        case ERR_FILE:           return "File error";
        case ERR_LEXICAL:        return "Lexical error";
        case ERR_SYNTAX:         return "Syntax error";
        case ERR_RUNTIME:        return "Runtime error";
        case ERR_RESOURCE_LIMIT: return "Resource-limit error";
        default:                 return "Unknown error";
    }
}

static void print_caret_line(const char *line_text, size_t column, FILE *out) {
    size_t line_len = strlen(line_text);
    size_t target_col = (column > 0) ? (column - 1) : 0;

    fprintf(out, "  %s\n  ", line_text);
    for (size_t i = 0; i < target_col; ++i) {
        char pad = (i < line_len && line_text[i] == '\t') ? '\t' : ' ';
        fputc(pad, out);
    }
    fputs("^\n", out);
}

void error_print(const MiniError *err, const struct SourceBuffer *source, FILE *out) {
    if (!err || err->category == ERR_NONE) {
        return;
    }
    if (!out) {
        out = stderr;
    }

    const char *file = (err->filename && err->filename[0] != '\0') ? err->filename : "<unknown>";
    const char *cat = error_category_name(err->category);

    if (err->line > 0) {
        size_t col = (err->column > 0) ? err->column : 1;
        fprintf(out, "%s:%zu:%zu: %s: %s\n", file, err->line, col, cat, err->message);
    } else {
        fprintf(out, "%s: %s: %s\n", file, cat, err->message);
    }

    if (source && err->line > 0 && err->line <= source->line_count) {
        char *line_text = source_get_line_text(source, err->line);
        if (line_text) {
            print_caret_line(line_text, err->column, out);
            free(line_text);
        }
    }
}
