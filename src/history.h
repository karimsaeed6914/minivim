#ifndef HISTORY_H
#define HISTORY_H

#include "buffer.h"

#define UNDO_LEVELS 100

typedef struct {
    Buffer buffer;
    size_t row, col;
    size_t top;
    size_t below;
    unsigned long id;
} Snapshot;

typedef struct {
    Snapshot items[UNDO_LEVELS];
    size_t count;
} Stack;

typedef struct {
    Stack undo, redo;
    Snapshot pending;
    int changed;
    unsigned long current_id, saved_id, last_id;
} History;

int history_begin(History *h, const Buffer *buf, size_t row, size_t col);
void history_touch(History *h, size_t row, size_t below);
void history_commit(History *h);
void history_cancel(History *h);
int history_undo(History *h, Buffer *buf, size_t *row, size_t *col);
int history_redo(History *h, Buffer *buf, size_t *row, size_t *col);
void history_mark_saved(History *h);
int history_modified(const History *h);
void history_free(History *h);

#endif
