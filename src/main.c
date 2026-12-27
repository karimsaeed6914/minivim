#include "editor.h"
#include "bonus.h"
#include "vim_io.h"

/* Reads the text after ':'. Returns 1 if the editor should quit. */
static int read_prompt(char prefix, char *text, size_t size)
{
    size_t len = 0;
    text[0] = '\0';

    for (;;) {
        move_cursor(SCREEN_ROWS, 1);
        printf("\033[K%c%s", prefix, text);
        fflush(stdout);

        int key = read_key();
        if (key == VIM_KEY_EOF || key == VIM_KEY_ESC)
            return 0;
        if (key == VIM_KEY_ENTER)
            return 1;
        if (key == VIM_KEY_BACKSPACE) {
            if (len == 0)
                return 0;
            text[--len] = '\0';
        } else if (key >= 32 && key <= 126 && len + 1 < size) {
            text[len++] = (char)key;
            text[len] = '\0';
        }
    }
}

/* Runs a ':' command. Returns 1 if the editor should quit. */
static int run_command(Editor *ed)
{
    char command[32];

    if (!read_prompt(':', command, sizeof command))
        return 0;
    if (strcmp(command, "q!") == 0)
        return 1;
    if (strcmp(command, "q") == 0) {
        if (!history_modified(&ed->history))
            return 1;
        ed->message = "No write since last change (add ! to override)";
    } else if (strcmp(command, "w") == 0 || strcmp(command, "wq") == 0) {
        if (buffer_save(&ed->buffer, ed->filename) != 0) {
            ed->message = "Could not write the file";
            return 0;
        }
        history_mark_saved(&ed->history);
        ed->message = "Written";
        return command[1] == 'q';
    } else {
        ed->message = "Not a command";
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return EXIT_FAILURE;
    }

    Editor ed = {0};
    const char *error = "";
    ed.filename = argv[1];
    ed.message = "";
    if (buffer_load(&ed.buffer, ed.filename, &error) != 0) {
        fprintf(stderr, "%s: %s\n", ed.filename, error);
        return EXIT_FAILURE;
    }

    static char out[1 << 16];
    setvbuf(stdout, out, _IOFBF, sizeof out);
    clear_screen();

    int quit = 0;
    while (!quit) {
        editor_draw(&ed);
        int key = read_key();
        ed.message = "";
        if (key == VIM_KEY_EOF)
            quit = 1;
        else if (key == ':' && !ed.insert_mode && !ed.pending)
            quit = run_command(&ed);
        else if (key == '/' && !ed.insert_mode && !ed.pending) {
            char pattern[sizeof ed.search];
            if (read_prompt('/', pattern, sizeof pattern))
                bonus_search(&ed, pattern);
        } else
            bonus_dispatch(&ed, key);
    }

    clear_screen();
    bonus_free(&ed);
    history_free(&ed.history);
    buffer_free(&ed.buffer);
    return EXIT_SUCCESS;
}