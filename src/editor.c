#include "editor.h"
#include "bonus.h"
#include "vim_io.h"

/* In Normal mode the cursor cannot go past the last character. */
size_t last_col(const Editor *ed)
{
    size_t len = strlen(ed->buffer.lines[ed->row]);
    return len ? len - 1 : 0;
}

void editor_move(Editor *ed, int key)
{
    if (key == 'h' && ed->col > 0) {
        ed->wanted_col = --ed->col;
    } else if (key == 'l' && ed->col < last_col(ed)) {
        ed->wanted_col = ++ed->col;
    } else if ((key == 'j' && ed->row + 1 < ed->buffer.count) ||
               (key == 'k' && ed->row > 0)) {
        ed->row = (key == 'j') ? ed->row + 1 : ed->row - 1;
        ed->col = ed->wanted_col < last_col(ed) ? ed->wanted_col : last_col(ed);
    }
}

static void scroll_to_cursor(Editor *ed)
{
    if (ed->row < ed->top)
        ed->top = ed->row;
    if (ed->row >= ed->top + TEXT_ROWS)
        ed->top = ed->row - TEXT_ROWS + 1;
    if (ed->col < ed->left)
        ed->left = ed->col;
    if (ed->col >= ed->left + SCREEN_COLS)
        ed->left = ed->col - SCREEN_COLS + 1;
}

void editor_draw(Editor *ed)
{
    char status[SCREEN_COLS];

    scroll_to_cursor(ed);
    vim_init();
    fputs("\033[?25l\033[H", stdout);      /* hide cursor, go home */
    for (size_t i = 0; i < TEXT_ROWS; i++) {
        size_t line = ed->top + i;
        fputs("\033[K", stdout);            /* erase the old row */
        if (line >= ed->buffer.count)
            puts("~");
        else if (strlen(ed->buffer.lines[line]) > ed->left)
            printf("%.*s\n", SCREEN_COLS, ed->buffer.lines[line] + ed->left);
        else
            putchar('\n');
    }
    snprintf(status, sizeof status, "%s | %.30s | %zu,%zu | %s",
             ed->insert_mode ? "INSERT" : "NORMAL", ed->filename, ed->row + 1, ed->col + 1, ed->message);
    fputs("\033[K", stdout);
    fputs(status, stdout);
    fputs("\033[?25h", stdout);             /* show cursor */
    move_cursor((int)(ed->row - ed->top) + 1, (int)(ed->col - ed->left) + 1);
}

static const char *NO_MEMORY = "Out of memory: change refused";

void touch(Editor *ed, size_t row)
{
    history_touch(&ed->history, row, ed->buffer.count - row - 1);
}

static void delete_under_cursor(Editor *ed)
{
    if (ed->buffer.lines[ed->row][0] == '\0')
        return;
    if (history_begin(&ed->history, &ed->buffer, ed->row, ed->col) != 0) {
        ed->message = NO_MEMORY;
        return;
    }
    bonus_set_register(ed, ed->buffer.lines[ed->row] + ed->col, 1, 0);
    buffer_delete_char(&ed->buffer, ed->row, ed->col);
    touch(ed, ed->row);
    if (ed->col > last_col(ed))
        ed->col = last_col(ed);
    ed->wanted_col = ed->col;
    history_commit(&ed->history);
}

static void delete_current_line(Editor *ed)
{
    if (ed->buffer.empty)
        return;
    if (history_begin(&ed->history, &ed->buffer, ed->row, ed->col) != 0) {
        ed->message = NO_MEMORY;
        return;
    }
    const char *line = ed->buffer.lines[ed->row];
    bonus_set_register(ed, line, strlen(line), 1);
    buffer_delete_line(&ed->buffer, ed->row);
    history_touch(&ed->history, ed->row,
                  ed->buffer.count > ed->row ? ed->buffer.count - ed->row : 0);
    if (ed->row >= ed->buffer.count)
        ed->row = ed->buffer.count - 1;
    /* Like Vim: go to the first non-blank character. */
    ed->col = strspn(ed->buffer.lines[ed->row], " ");
    if (ed->col > last_col(ed))
        ed->col = last_col(ed);
    ed->wanted_col = ed->col;
    history_commit(&ed->history);
}

static void start_insert(Editor *ed, int key)
{
    if (history_begin(&ed->history, &ed->buffer, ed->row, ed->col) != 0) {
        ed->message = NO_MEMORY;
        return;
    }
    if (key == 'a' && ed->buffer.lines[ed->row][0] != '\0')
        ed->col++;
    if (key == 'A')
        ed->col = strlen(ed->buffer.lines[ed->row]);
    if (key == 'I')
        ed->col = strspn(ed->buffer.lines[ed->row], " ");
    if (key == 'o' || key == 'O') {
        size_t row = ed->row + (key == 'o');
        if (buffer_insert_line(&ed->buffer, row, "") != 0) {
            ed->message = NO_MEMORY;
            history_cancel(&ed->history);
            return;
        }
        ed->row = row;
        ed->col = 0;
        touch(ed, row);
    }
    ed->insert_mode = 1;
}

static void stop_insert(Editor *ed)
{
    ed->insert_mode = 0;
    if (ed->col > 0)
        ed->col--;
    ed->wanted_col = ed->col;
    history_commit(&ed->history);
}

void editor_insert_key(Editor *ed, int key)
{
    Buffer *buf = &ed->buffer;

    if (key == VIM_KEY_ESC) {
        stop_insert(ed);
        return;
    }
    if (key >= 32 && key <= 126) {
        if (buffer_insert_char(buf, ed->row, ed->col, (char)key) != 0) {
            ed->message = NO_MEMORY;
            return;
        }
        ed->col++;
    } else if (key == VIM_KEY_ENTER) {
        if (buffer_split_line(buf, ed->row, ed->col) != 0) {
            ed->message = NO_MEMORY;
            return;
        }
        touch(ed, ed->row);
        ed->row++;
        ed->col = 0;
        touch(ed, ed->row);
    } else if (key == VIM_KEY_BACKSPACE && ed->col > 0) {
        buffer_delete_char(buf, ed->row, --ed->col);
    } else if (key == VIM_KEY_BACKSPACE && ed->row > 0) {
        size_t col = strlen(buf->lines[ed->row - 1]);
        if (buffer_join_lines(buf, ed->row - 1) != 0) {
            ed->message = NO_MEMORY;
            return;
        }
        ed->row--;
        ed->col = col;
    } else {
        return;
    }
    touch(ed, ed->row);
}

static void undo_or_redo(Editor *ed, int redo)
{
    int done = redo ? history_redo(&ed->history, &ed->buffer, &ed->row, &ed->col)
                    : history_undo(&ed->history, &ed->buffer, &ed->row, &ed->col);
    if (!done) {
        ed->message = redo ? "Already at newest change"
                           : "Already at oldest change";
        return;
    }
    if (ed->row >= ed->buffer.count)
        ed->row = ed->buffer.count - 1;
    if (ed->col > last_col(ed))
        ed->col = last_col(ed);
    ed->wanted_col = ed->col;
}

void editor_normal_key(Editor *ed, int key)
{
    int pending = ed->pending;
    ed->pending = 0;
    if (pending) {              /* second key of dd, yy or gg */
        if (key == pending && key == 'd')
            delete_current_line(ed);
        else if (key == pending)
            bonus_key(ed, key);
        return;
    }
    switch (key) {
    case 'd': case 'y': case 'g': ed->pending = key; break;
    case 'x': delete_under_cursor(ed); break;
    case 'i': case 'a': case 'o': case 'O': case 'A': case 'I': start_insert(ed, key); break;
    case 'u': undo_or_redo(ed, 0); break;
    case VIM_KEY_CTRL_R: undo_or_redo(ed, 1); break;
    case 'h': case 'j': case 'k': case 'l': editor_move(ed, key); break;
    default: bonus_key(ed, key); break;
    }
}