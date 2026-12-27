#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

typedef struct {
    char **lines;    /* each line is a '\0' terminated string without '\n' */
    size_t count;
    size_t capacity;
    int empty;       /* 1: no text at all, saved as a 0 byte file */
} Buffer;

/* Returns 0 on success, -1 on failure (and sets *error). */
int buffer_load(Buffer *buf, const char *path, const char **error);
void buffer_free(Buffer *buf);

/* All of these return 0 on success and -1 if memory runs out (or writing
 * fails); in that case the buffer is left unchanged. */
int buffer_save(const Buffer *buf, const char *path);
int buffer_copy(Buffer *dst, const Buffer *src);
int buffer_insert_line(Buffer *buf, size_t row, const char *text);
void buffer_delete_line(Buffer *buf, size_t row);
int buffer_insert_char(Buffer *buf, size_t row, size_t col, char c);
void buffer_delete_char(Buffer *buf, size_t row, size_t col);
int buffer_split_line(Buffer *buf, size_t row, size_t col);
int buffer_join_lines(Buffer *buf, size_t row);    /* joins row and row+1 */

#endif
