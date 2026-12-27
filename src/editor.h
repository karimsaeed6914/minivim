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
    int pending;              /* first key of dd, yy or gg */

    char *reg;                /* text of the last yy, dd or x */
    int reg_linewise;         /* 1: whole line, 0: characters */
    char search[64];          /* last search pattern */
    int *typing, *last;       /* keys of the current / last change, for . */
    size_t typing_len, typing_cap, last_len;
    unsigned long before_id;  /* text version when the command started */
    History history;
} Editor;

void editor_move(Editor *ed, int key);
void editor_normal_key(Editor *ed, int key);
void editor_insert_key(Editor *ed, int key);
size_t last_col(const Editor *ed);
/* Records that "row" was edited and the lines after it were not. */
void touch(Editor *ed, size_t row);
void editor_draw(Editor *ed);

#endif
