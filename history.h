#ifndef HISTORY_H
#define HISTORY_H

#include "buffer.h"

#define UNDO_LEVELS 100

/* The whole text as it was on the other side of one change. */
typedef struct {
    Buffer buffer;
    size_t row, col;             /* cursor before the change */
    size_t top;                  /* first line touched by the change */
    size_t below;                /* lines after the change, untouched */
    unsigned long id;            /* identifies this version of the text */
} Snapshot;

typedef struct {
    Snapshot items[UNDO_LEVELS];
    size_t count;
} Stack;

typedef struct {
    Stack undo, redo;
    Snapshot pending;            /* change that is in progress */
    int changed;
    unsigned long current_id, saved_id, last_id;
} History;

/* Call before changing the text. Returns -1 if memory runs out. */
int history_begin(History *h, const Buffer *buf, size_t row, size_t col);
/* Call after each edit: the line that changed and how many lines after it
 * were not affected. */
void history_touch(History *h, size_t row, size_t below);
/* Ends a change. Nothing is recorded unless the change was marked. */
void history_commit(History *h);
void history_cancel(History *h);
/* Return 0 if there is nothing to undo / redo. */
int history_undo(History *h, Buffer *buf, size_t *row, size_t *col);
int history_redo(History *h, Buffer *buf, size_t *row, size_t *col);
void history_mark_saved(History *h);
int history_modified(const History *h);
void history_free(History *h);

#endif
