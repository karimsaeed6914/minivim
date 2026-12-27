# Mini-Vim

A lightweight, modal terminal text editor written in C (`-std=c11`), built as the final course project for **CS221: Computer Programming 1** at the **Faculty of Engineering, Alexandria University** (Computer and Systems Engineering Department).

## Team & Supervision

* **Authors:** Karim Saeed, Saleh Mohamed
* **Instructor:** Prof. Dr. Marwan Torki
* **Teaching Assistant:** Eng. Karim Alaa

## Overview

Mini-Vim recreates core Vim behavior in the terminal without external libraries such as `ncurses`. It uses only the C standard library and the provided `vim_io.h` terminal helper.

## Build and Run

```bash
make                  # build
./minivim <filename>  # open a file (created on save if it does not exist)
make test             # run the automated tests
make clean            # remove build files
```

The terminal must be at least **80 columns by 24 rows**.

## Keys

### Normal mode

| Keys | Action |
|---|---|
| `h` `j` `k` `l` | Move left, down, up, right |
| `0` / `$` | Start / end of line |
| `w` / `b` | Next / previous word |
| `gg` / `G` | First / last line |
| `i` / `a` | Insert before / after the cursor |
| `I` / `A` | Insert at the first non-blank / end of line |
| `o` / `O` | Open a new line below / above |
| `x` | Delete the character under the cursor |
| `dd` | Delete the line |
| `yy` | Copy the line |
| `p` | Paste what was last copied or deleted |
| `.` | Repeat the last change |
| `u` / `Ctrl-R` | Undo / redo |
| `/text` | Search forward (plain text, wraps around) |
| `n` | Next match |

### Insert mode

Type printable characters. `Enter` splits the line, `Backspace` deletes or joins lines, and `Esc` returns to Normal mode.

### Commands

| Command | Action |
|---|---|
| `:w` | Save |
| `:q` | Quit (refused if there are unsaved changes) |
| `:wq` | Save and quit |
| `:q!` | Quit without saving |

## Features

* **Dynamic text buffer:** no fixed limit on the number of lines or their length.
* **Undo and redo:** 100 levels. A whole Insert session is one step.
* **Scrolling:** vertical and horizontal.
* **Status bar:** mode, filename, cursor position and messages.

## Limitations

* Only printable ASCII is supported. Files containing tabs, CR or non-ASCII characters are rejected.
* Arrow keys and number prefixes (such as `3dd`) are not supported.
* Search does not support regular expressions.

## Project Structure

```text
.
├── Makefile
├── README.md
├── vim_io.h          # Provided terminal helper (unmodified)
├── src/
│   ├── main.c        # Main loop, ':' commands, '/' prompt
│   ├── editor.c/.h   # Modes, cursor, editing, screen drawing
│   ├── buffer.c/.h   # Text storage, loading and saving
│   ├── history.c/.h  # Undo and redo
│   └── bonus.c/.h    # Extra motions, copy/paste, search, repeat
└── tests/            # Keystroke scripts, input and expected files
```
