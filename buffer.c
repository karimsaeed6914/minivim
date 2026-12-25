#include "buffer.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Appends a copy of the first len characters of text as a new line. */
static int buffer_append(Buffer *buf, const char *text, size_t len)
{
    if (buf->count == buf->capacity) {
        size_t new_capacity = buf->capacity ? buf->capacity * 2 : 16;
        char **lines = realloc(buf->lines, new_capacity * sizeof *lines);
        if (lines == NULL)
            return -1;
        buf->lines = lines;
        buf->capacity = new_capacity;
    }
    char *line = malloc(len + 1);
    if (line == NULL)
        return -1;
    if (len > 0)
        memcpy(line, text, len);
    line[len] = '\0';
    buf->lines[buf->count++] = line;
    return 0;
}

static int read_lines(Buffer *buf, FILE *file, const char **error)
{
    char *line = NULL;
    size_t len = 0, capacity = 0;
    int c;

    while ((c = fgetc(file)) != EOF) {
        if (c == '\n') {
            if (buffer_append(buf, line, len) != 0)
                goto no_memory;
            len = 0;
            continue;
        }
        if (c < 32 || c > 126) {
            *error = "unsupported character (tab, CR or non-ASCII)";
            free(line);
            return -1;
        }
        if (len == capacity) {
            size_t new_capacity = capacity ? capacity * 2 : 128;
            char *bigger = realloc(line, new_capacity);
            if (bigger == NULL)
                goto no_memory;
            line = bigger;
            capacity = new_capacity;
        }
        line[len++] = (char)c;
    }
    if (ferror(file)) {
        *error = "could not read the file";
        free(line);
        return -1;
    }
    if (len > 0 && buffer_append(buf, line, len) != 0)
        goto no_memory;
    free(line);
    return 0;

no_memory:
    *error = "out of memory";
    free(line);
    return -1;
}

int buffer_load(Buffer *buf, const char *path, const char **error)
{
    buf->lines = NULL;
    buf->count = 0;
    buf->capacity = 0;
    buf->empty = 0;

    FILE *file = fopen(path, "rb");
    if (file == NULL && errno != ENOENT) {
        *error = "could not open the file";
        return -1;
    }
    if (file != NULL) {
        int result = read_lines(buf, file, error);
        fclose(file);
        if (result != 0) {
            buffer_free(buf);
            return -1;
        }
    }
    /* The editor always has at least one (possibly empty) line. */
    if (buf->count == 0) {
        if (buffer_append(buf, "", 0) != 0) {
            *error = "out of memory";
            buffer_free(buf);
            return -1;
        }
        buf->empty = 1;
    }
    return 0;
}

void buffer_free(Buffer *buf)
{
    for (size_t i = 0; i < buf->count; i++)
        free(buf->lines[i]);
    free(buf->lines);
    buf->lines = NULL;
    buf->count = 0;
    buf->capacity = 0;
}

int buffer_save(const Buffer *buf, const char *path)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return -1;
    int failed = 0;
    for (size_t i = 0; !buf->empty && i < buf->count && !failed; i++)
        failed = fputs(buf->lines[i], file) == EOF || fputc('\n', file) == EOF;
    if (fclose(file) != 0)
        failed = 1;
    return failed ? -1 : 0;
}

int buffer_copy(Buffer *dst, const Buffer *src)
{
    Buffer copy = {0};
    for (size_t i = 0; i < src->count; i++) {
        if (buffer_append(&copy, src->lines[i], strlen(src->lines[i])) != 0) {
            buffer_free(&copy);
            return -1;
        }
    }
    copy.empty = src->empty;
    *dst = copy;
    return 0;
}

int buffer_insert_line(Buffer *buf, size_t row, const char *text)
{
    if (buffer_append(buf, text, strlen(text)) != 0)
        return -1;
    /* Move the new line from the end to its place. */
    char *line = buf->lines[buf->count - 1];
    memmove(&buf->lines[row + 1], &buf->lines[row],
            (buf->count - 1 - row) * sizeof *buf->lines);
    buf->lines[row] = line;
    buf->empty = 0;
    return 0;
}

void buffer_delete_line(Buffer *buf, size_t row)
{
    if (buf->count == 1) {          /* keep one empty line */
        buf->lines[0][0] = '\0';
        buf->empty = 1;
        return;
    }
    free(buf->lines[row]);
    memmove(&buf->lines[row], &buf->lines[row + 1],
            (buf->count - row - 1) * sizeof *buf->lines);
    buf->count--;
}

int buffer_insert_char(Buffer *buf, size_t row, size_t col, char c)
{
    size_t len = strlen(buf->lines[row]);
    char *line = realloc(buf->lines[row], len + 2);
    if (line == NULL)
        return -1;
    memmove(line + col + 1, line + col, len - col + 1);
    line[col] = c;
    buf->lines[row] = line;
    buf->empty = 0;
    return 0;
}

void buffer_delete_char(Buffer *buf, size_t row, size_t col)
{
    char *line = buf->lines[row];
    memmove(line + col, line + col + 1, strlen(line + col));
}

int buffer_split_line(Buffer *buf, size_t row, size_t col)
{
    if (buffer_insert_line(buf, row + 1, buf->lines[row] + col) != 0)
        return -1;
    buf->lines[row][col] = '\0';
    return 0;
}

int buffer_join_lines(Buffer *buf, size_t row)
{
    size_t first = strlen(buf->lines[row]);
    size_t second = strlen(buf->lines[row + 1]);
    char *line = realloc(buf->lines[row], first + second + 1);
    if (line == NULL)
        return -1;
    memcpy(line + first, buf->lines[row + 1], second + 1);
    buf->lines[row] = line;
    buffer_delete_line(buf, row + 1);
    return 0;
}
