#define _POSIX_C_SOURCE 200809L
#include "source.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char *dup_cstring(const char *s) {
    if (!s) {
        return NULL;
    }
    size_t len = strlen(s);
    char *copy = (char *)malloc(len + 1);
    if (!copy) {
        return NULL;
    }
    memcpy(copy, s, len + 1);
    return copy;
}

static void set_file_error(MiniError *err, const char *filename, const char *msg) {
    if (!err) {
        return;
    }
    err->category = ERR_FILE;
    err->filename = filename ? filename : "<unknown>";
    err->line = 0;
    err->column = 0;
    snprintf(err->message, sizeof(err->message), "%s", msg);
}

static bool build_line_index(SourceBuffer *buf, MiniError *err) {
    size_t cap = 64;
    size_t *offsets = (size_t *)malloc(cap * sizeof(size_t));
    if (!offsets) {
        set_file_error(err, buf->filename, "out of memory indexing source lines");
        return false;
    }

    size_t count = 0;
    offsets[count++] = 0; /* Line 1 always starts at byte offset 0 */

    for (size_t i = 0; i < buf->length; ++i) {
        if (buf->content[i] == '\n') {
            if (count == cap) {
                size_t new_cap = cap * 2;
                size_t *grown = (size_t *)realloc(offsets, new_cap * sizeof(size_t));
                if (!grown) {
                    free(offsets);
                    set_file_error(err, buf->filename, "out of memory expanding line index");
                    return false;
                }
                offsets = grown;
                cap = new_cap;
            }
            offsets[count++] = i + 1;
        }
    }

    buf->line_offsets = offsets;
    buf->line_count = count;
    return true;
}

bool source_load_string(const char *virtual_name, const char *text, SourceBuffer *out_buf, MiniError *err) {
    if (!out_buf) {
        return false;
    }
    memset(out_buf, 0, sizeof(*out_buf));

    const char *name = virtual_name ? virtual_name : "<memory>";
    if (!text) {
        set_file_error(err, name, "source buffer text is NULL");
        return false;
    }

    size_t len = strlen(text);
    if (len > MINILANG_MAX_SOURCE_SIZE) {
        char msg[256];
        snprintf(msg, sizeof(msg), "source size (%zu bytes) exceeds maximum limit (%u bytes)",
                 len, MINILANG_MAX_SOURCE_SIZE);
        set_file_error(err, name, msg);
        return false;
    }

    out_buf->filename = dup_cstring(name);
    out_buf->content = dup_cstring(text);
    if (!out_buf->filename || !out_buf->content) {
        source_free(out_buf);
        set_file_error(err, name, "out of memory allocating source buffer");
        return false;
    }
    out_buf->length = len;

    if (!build_line_index(out_buf, err)) {
        source_free(out_buf);
        return false;
    }

    return true;
}

bool source_load_file(const char *path, SourceBuffer *out_buf, MiniError *err) {
    if (!out_buf) {
        return false;
    }
    memset(out_buf, 0, sizeof(*out_buf));

    if (!path || path[0] == '\0') {
        set_file_error(err, "<none>", "no source file path provided");
        return false;
    }

    struct stat st;
    if (stat(path, &st) != 0) {
        char msg[256];
        snprintf(msg, sizeof(msg), "cannot access file '%s': %s", path, strerror(errno));
        set_file_error(err, path, msg);
        return false;
    }

    if (S_ISDIR(st.st_mode)) {
        char msg[256];
        snprintf(msg, sizeof(msg), "path '%s' is a directory, expected a .ml file", path);
        set_file_error(err, path, msg);
        return false;
    }

    if (st.st_size < 0 || (size_t)st.st_size > MINILANG_MAX_SOURCE_SIZE) {
        char msg[256];
        snprintf(msg, sizeof(msg), "file '%s' exceeds maximum allowed size of %u bytes",
                 path, MINILANG_MAX_SOURCE_SIZE);
        set_file_error(err, path, msg);
        return false;
    }

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        char msg[256];
        snprintf(msg, sizeof(msg), "cannot open file '%s': %s", path, strerror(errno));
        set_file_error(err, path, msg);
        return false;
    }

    size_t expected_size = (size_t)st.st_size;
    char *buffer = (char *)malloc(expected_size + 1);
    if (!buffer) {
        fclose(fp);
        set_file_error(err, path, "out of memory reading source file");
        return false;
    }

    size_t total_read = 0;
    while (total_read < expected_size) {
        size_t n = fread(buffer + total_read, 1, expected_size - total_read, fp);
        if (n == 0) {
            if (ferror(fp)) {
                free(buffer);
                fclose(fp);
                set_file_error(err, path, "I/O error while reading source file");
                return false;
            }
            break;
        }
        total_read += n;
    }

    /* Check if file grew past limit while reading (e.g., special streams) */
    int extra = fgetc(fp);
    if (extra != EOF) {
        free(buffer);
        fclose(fp);
        set_file_error(err, path, "source stream exceeds maximum allowed size");
        return false;
    }

    fclose(fp);
    buffer[total_read] = '\0';

    out_buf->filename = dup_cstring(path);
    if (!out_buf->filename) {
        free(buffer);
        set_file_error(err, path, "out of memory storing filename");
        return false;
    }

    out_buf->content = buffer;
    out_buf->length = total_read;

    if (!build_line_index(out_buf, err)) {
        source_free(out_buf);
        return false;
    }

    return true;
}

void source_get_line_col(const SourceBuffer *buf, size_t offset, size_t *out_line, size_t *out_col) {
    if (!buf || buf->line_count == 0 || !buf->line_offsets) {
        if (out_line) *out_line = 1;
        if (out_col) *out_col = 1;
        return;
    }

    if (offset > buf->length) {
        offset = buf->length;
    }

    /* Binary search for the largest line_offsets[mid] <= offset */
    size_t low = 0;
    size_t high = buf->line_count - 1;
    while (low < high) {
        size_t mid = low + (high - low + 1) / 2;
        if (buf->line_offsets[mid] <= offset) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }

    if (out_line) {
        *out_line = low + 1; /* 1-based line */
    }
    if (out_col) {
        *out_col = (offset - buf->line_offsets[low]) + 1; /* 1-based column */
    }
}

char *source_get_line_text(const SourceBuffer *buf, size_t line_num) {
    if (!buf || !buf->content || !buf->line_offsets || line_num == 0 || line_num > buf->line_count) {
        return NULL;
    }

    size_t start = buf->line_offsets[line_num - 1];
    size_t end = (line_num < buf->line_count) ? buf->line_offsets[line_num] : buf->length;

    /* Strip trailing \n and \r */
    while (end > start && (buf->content[end - 1] == '\n' || buf->content[end - 1] == '\r')) {
        end--;
    }

    size_t slice_len = end - start;
    char *line = (char *)malloc(slice_len + 1);
    if (!line) {
        return NULL;
    }
    memcpy(line, buf->content + start, slice_len);
    line[slice_len] = '\0';
    return line;
}

void source_free(SourceBuffer *buf) {
    if (!buf) {
        return;
    }
    free(buf->filename);
    free(buf->content);
    free(buf->line_offsets);
    memset(buf, 0, sizeof(*buf));
}