#ifndef MINILANG_SOURCE_H
#define MINILANG_SOURCE_H

#include <stdbool.h>
#include <stddef.h>
#include "error.h"

/* Maximum allowed MiniLang source file size: 1 MiB (1,048,576 bytes) */
#define MINILANG_MAX_SOURCE_SIZE (1024U * 1024U)

typedef struct SourceBuffer {
    char *filename;         /* Heap-allocated copy of file path */
    char *content;          /* Null-terminated source text (never NULL after load) */
    size_t length;          /* Byte length excluding null terminator */
    size_t *line_offsets;   /* Dynamic array of starting byte offsets for each 1-based line */
    size_t line_count;      /* Total number of lines (at least 1, even for empty files) */
} SourceBuffer;

/*
 * Loads a MiniLang source file into memory.
 * - Rejects NULL path, missing/unreadable files, directories, and files > MINILANG_MAX_SOURCE_SIZE.
 * - Empty files (0 bytes) succeed with content = "" and length = 0.
 * - Populates err on failure and returns false.
 */
bool source_load_file(const char *path, SourceBuffer *out_buf, MiniError *err);

/*
 * Initializes a SourceBuffer directly from an in-memory C string (useful for unit tests).
 * - Rejects strings exceeding MINILANG_MAX_SOURCE_SIZE.
 */
bool source_load_string(const char *virtual_name, const char *text, SourceBuffer *out_buf, MiniError *err);

/*
 * Resolves a 0-based byte offset into 1-based line and column numbers.
 * Clamps offset to buf->length if out of bounds.
 */
void source_get_line_col(const SourceBuffer *buf, size_t offset, size_t *out_line, size_t *out_col);

/*
 * Extracts a heap-allocated copy of the 1-based `line_num` (without trailing \r or \n)
 * for diagnostic caret reporting. Caller must free() the returned string.
 * Returns NULL if line_num is out of range or allocation fails.
 */
char *source_get_line_text(const SourceBuffer *buf, size_t line_num);

/*
 * Releases all heap memory owned by SourceBuffer and zeroes its fields.
 */
void source_free(SourceBuffer *buf);

#endif /* MINILANG_SOURCE_H */