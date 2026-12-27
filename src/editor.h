#ifndef EDITOR_H
#define EDITOR_H

#include "buffer.h"
#include "history.h"

#define SCREEN_ROWS 24
#define SCREEN_COLS 80
#define TEXT_ROWS (SCREEN_ROWS - 1)

typedef struct {
    Buffer buffer;
    const char *filename;
    size_t row, col;
    size_t wanted_col;
    size_t top, left;
    const char *message;
    int insert_mode;
    int pending;

    char *reg;
    int reg_linewise;
    char search[64];
    int *typing, *last;
    size_t typing_len, typing_cap, last_len;
    unsigned long before_id;
    History history;
} Editor;

void editor_move(Editor *ed, int key);
void editor_normal_key(Editor *ed, int key);
void editor_insert_key(Editor *ed, int key);
size_t last_col(const Editor *ed);
void touch(Editor *ed, size_t row);
void editor_draw(Editor *ed);

#endif
