#include "history.h"

#include <string.h>

static void stack_clear(Stack *s)
{
    for (size_t i = 0; i < s->count; i++)
        buffer_free(&s->items[i].buffer);
    s->count = 0;
}

/* When the stack is full the oldest snapshot is dropped. */
static void stack_push(Stack *s, Snapshot item)
{
    if (s->count == UNDO_LEVELS) {
        buffer_free(&s->items[0].buffer);
        memmove(&s->items[0], &s->items[1],
                (UNDO_LEVELS - 1) * sizeof s->items[0]);
        s->count--;
    }
    s->items[s->count++] = item;
}

int history_begin(History *h, const Buffer *buf, size_t row, size_t col)
{
    if (buffer_copy(&h->pending.buffer, buf) != 0)
        return -1;
    h->pending.row = row;
    h->pending.col = col;
    h->pending.id = h->current_id;
    h->changed = 0;
    return 0;
}

void history_touch(History *h, size_t row, size_t below)
{
    if (!h->changed || row < h->pending.top)
        h->pending.top = row;
    if (!h->changed || below < h->pending.below)
        h->pending.below = below;
    h->changed = 1;
}

void history_cancel(History *h)
{
    buffer_free(&h->pending.buffer);
}

void history_commit(History *h)
{
    if (!h->changed) {
        history_cancel(h);
        return;
    }
    stack_push(&h->undo, h->pending);
    memset(&h->pending.buffer, 0, sizeof h->pending.buffer);
    stack_clear(&h->redo);
    h->current_id = ++h->last_id;
}

/* Where Vim puts the cursor after undo/redo: on the first line that changed.
 * If that is where the cursor was before the change (or just below it), the
 * old position is used, otherwise the first non-blank of the line. */
static void place_cursor(const Buffer *old, const Buffer *new,
                         const Snapshot *item, size_t *row, size_t *col)
{
    size_t first = item->top;
    size_t old_end = old->count > item->below ? old->count - item->below : 0;
    size_t new_end = new->count > item->below ? new->count - item->below : 0;
    while (first < old_end && first < new_end &&
           strcmp(old->lines[first], new->lines[first]) == 0)
        first++;
    if (first >= new->count)
        first = new->count - 1;
    if (first == item->row + 1)
        first = item->row;
    *row = first;
    *col = first == item->row ? item->col : strspn(new->lines[first], " ");
}

/* Swaps the current text with the top snapshot of "from". */
static int step(History *h, Stack *from, Stack *to, Buffer *buf,
                size_t *row, size_t *col)
{
    if (from->count == 0)
        return 0;
    Snapshot item = from->items[--from->count];
    Snapshot other = item;
    other.buffer = *buf;
    other.id = h->current_id;
    place_cursor(buf, &item.buffer, &item, row, col);
    stack_push(to, other);
    *buf = item.buffer;
    h->current_id = item.id;
    return 1;
}

int history_undo(History *h, Buffer *buf, size_t *row, size_t *col)
{
    return step(h, &h->undo, &h->redo, buf, row, col);
}

int history_redo(History *h, Buffer *buf, size_t *row, size_t *col)
{
    return step(h, &h->redo, &h->undo, buf, row, col);
}

void history_mark_saved(History *h)
{
    h->saved_id = h->current_id;
}

int history_modified(const History *h)
{
    return h->current_id != h->saved_id;
}

void history_free(History *h)
{
    stack_clear(&h->undo);
    stack_clear(&h->redo);
    buffer_free(&h->pending.buffer);
}
