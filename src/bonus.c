#include "bonus.h"
#include "vim_io.h"

#include <ctype.h>
#include <stdint.h>

static const char *current_line(const Editor *ed)
{
    return ed->buffer.lines[ed->row];
}

/* Moves to a column and makes j / k remember it. */
static void set_col(Editor *ed, size_t col)
{
    ed->col = col < last_col(ed) ? col : last_col(ed);
    ed->wanted_col = ed->col;
}

static void goto_line(Editor *ed, size_t row)
{
    ed->row = row;
    set_col(ed, strspn(current_line(ed), " "));
}

/* 0: space, 1: letters, digits and _, 2: punctuation */
static int char_class(char c)
{
    if (c == ' ' || c == '\0')
        return 0;
    return (isalnum((unsigned char)c) || c == '_') ? 1 : 2;
}

static void word_forward(Editor *ed)
{
    size_t row = ed->row, col = ed->col;
    const char *line = current_line(ed);
    int start = char_class(line[col]);

    while (start != 0 && char_class(line[col]) == start)
        col++;
    for (;;) {
        while (line[col] == ' ')
            col++;
        if (line[col] != '\0')
            break;
        if (row + 1 == ed->buffer.count)
            break;
        line = ed->buffer.lines[++row];
        col = 0;
        if (line[0] == '\0')          /* an empty line counts as a word */
            break;
    }
    ed->row = row;
    set_col(ed, col);
}

static void word_backward(Editor *ed)
{
    size_t row = ed->row, col = ed->col;
    const char *line = current_line(ed);

    for (;;) {                        /* go back to a non-space character */
        if (col == 0) {
            if (row == 0)
                break;
            line = ed->buffer.lines[--row];
            col = strlen(line);
            if (col == 0)
                break;
        }
        if (line[--col] != ' ')
            break;
    }
    while (col > 0 && char_class(line[col - 1]) == char_class(line[col]) &&
           line[col] != ' ')
        col--;
    ed->row = row;
    set_col(ed, col);
}

void bonus_set_register(Editor *ed, const char *text, size_t len, int linewise)
{
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        ed->message = "Out of memory: not copied";
        return;
    }
    memcpy(copy, text, len);
    copy[len] = '\0';
    free(ed->reg);
    ed->reg = copy;
    ed->reg_linewise = linewise;
}

static void paste(Editor *ed)
{
    if (ed->reg == NULL) {
        ed->message = "Nothing to paste";
        return;
    }
    if (history_begin(&ed->history, &ed->buffer, ed->row, ed->col) != 0) {
        ed->message = "Out of memory: change refused";
        return;
    }
    if (ed->reg_linewise) {
        if (buffer_insert_line(&ed->buffer, ed->row + 1, ed->reg) == 0) {
            touch(ed, ed->row + 1);
            goto_line(ed, ed->row + 1);
        }
    } else {
        size_t col = ed->col + (current_line(ed)[0] != '\0');
        size_t i = 0;
        while (ed->reg[i] != '\0' &&
               buffer_insert_char(&ed->buffer, ed->row, col + i,
                                  ed->reg[i]) == 0)
            i++;
        if (i > 0) {
            touch(ed, ed->row);
            set_col(ed, col + i - 1);
        }
    }
    history_commit(&ed->history);
}

/* Looks after the cursor, wrapping around the end of the file. */
static void find_next(Editor *ed)
{
    if (ed->search[0] == '\0') {
        ed->message = "No previous search";
        return;
    }
    for (size_t i = 0; i <= ed->buffer.count; i++) {
        size_t row = (ed->row + i) % ed->buffer.count;
        const char *line = ed->buffer.lines[row];
        size_t from = i == 0 ? ed->col + 1 : 0;
        if (from > strlen(line))
            continue;
        const char *hit = strstr(line + from, ed->search);
        if (hit != NULL) {
            ed->row = row;
            set_col(ed, (size_t)(hit - line));
            return;
        }
    }
    ed->message = "Pattern not found";
}

void bonus_search(Editor *ed, const char *pattern)
{
    if (pattern[0] != '\0')
        snprintf(ed->search, sizeof ed->search, "%s", pattern);
    find_next(ed);
}

void bonus_key(Editor *ed, int key)
{
    switch (key) {
    case '0': set_col(ed, 0); break;
    case '$':
        set_col(ed, last_col(ed));
        ed->wanted_col = SIZE_MAX;    /* j and k stay at the line ends */
        break;
    case 'g': goto_line(ed, 0); break;          /* gg */
    case 'G': goto_line(ed, ed->buffer.count - 1); break;
    case 'w': word_forward(ed); break;
    case 'b': word_backward(ed); break;
    case 'y':                                   /* yy */
        bonus_set_register(ed, current_line(ed), strlen(current_line(ed)), 1);
        break;
    case 'p': paste(ed); break;
    case 'n': find_next(ed); break;
    default: break;                             /* unknown keys: ignore */
    }
}

static void run_key(Editor *ed, int key)
{
    if (ed->insert_mode)
        editor_insert_key(ed, key);
    else
        editor_normal_key(ed, key);
}

/* Types the keys of the last change again. */
static void repeat_change(Editor *ed)
{
    for (size_t i = 0; i < ed->last_len; i++)
        run_key(ed, ed->last[i]);
}

void bonus_dispatch(Editor *ed, int key)
{
    if (!ed->insert_mode && !ed->pending) {     /* a new command starts */
        if (key == '.') {
            repeat_change(ed);
            return;
        }
        ed->typing_len = 0;
        ed->before_id = ed->history.current_id;
    }
    if (ed->typing_len == ed->typing_cap) {
        size_t cap = ed->typing_cap ? ed->typing_cap * 2 : 64;
        int *bigger = realloc(ed->typing, cap * sizeof *bigger);
        if (bigger != NULL) {
            ed->typing = bigger;
            ed->typing_cap = cap;
        }
    }
    if (ed->typing_len < ed->typing_cap)
        ed->typing[ed->typing_len++] = key;

    run_key(ed, key);

    /* A finished command that changed the text becomes the one '.' repeats. */
    if (!ed->insert_mode && !ed->pending && key != 'u' &&
        key != VIM_KEY_CTRL_R && ed->history.current_id != ed->before_id) {
        int *copy = malloc(ed->typing_len * sizeof *copy);
        if (copy == NULL)
            return;
        memcpy(copy, ed->typing, ed->typing_len * sizeof *copy);
        free(ed->last);
        ed->last = copy;
        ed->last_len = ed->typing_len;
    }
}

void bonus_free(Editor *ed)
{
    free(ed->reg);
    free(ed->typing);
    free(ed->last);
}
