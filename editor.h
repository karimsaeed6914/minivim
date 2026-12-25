#ifndef EDITOR_H
#define EDITOR_H

#include "buffer.h"
#include "history.h"

#define SCREEN_ROWS 24    /* last row is the status bar */
#define SCREEN_COLS 80
#define TEXT_ROWS (SCREEN_ROWS - 1)

typedef struct {
    Buffer buffer;
    const char *filename;
    size_t row, col;          /* cursor, 0-based */
    size_t wanted_col;        /* column that j and k try to return to */
    size_t top, left;         /* first visible line and column */
    const char *message;
    int insert_mode;
    int pending_d;            /* the first d of dd was typed */
    History history;
} Editor;

void editor_move(Editor *ed, int key);
void editor_normal_key(Editor *ed, int key);
void editor_insert_key(Editor *ed, int key);
void editor_draw(Editor *ed);

#endif
