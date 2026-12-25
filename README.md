# Mini-Vim

A lightweight, modal terminal text editor written in C (`-std=c11`), built as the final course project for **CS221: Computer Programming 1** at the **Faculty of Engineering, Alexandria University** (Computer and Systems Engineering Department).

## Team & Supervision
* **Authors:** Karim Saeed, Saleh Mohamed
* **Instructor:** Prof. Dr. Marwan Torki
* **Teaching Assistant:** Eng. Karim Alaa

---

## Overview
**Mini-Vim** replicates core Vim behavior inside the terminal without external TUI libraries (such as `ncurses`), using only the C standard library and the provided `vim_io.h` terminal helper. It supports dynamic file loading and saving for arbitrarily large files, Normal and Insert modes, multi-step Undo/Redo, and both vertical and horizontal viewport scrolling.

## Features
* **Dynamic Text Buffer:** Handles files with any number of lines and lines exceeding 200 characters without data truncation.
* **Modal Editing:** Seamless switching between **Normal Mode** and **Insert Mode**, matching Vim's cursor boundary rules.
* **Undo & Redo History:** Supports at least 100 steps of `u` (Undo) and `Ctrl-R` (Redo), grouping entire Insert mode sessions as single undoable actions and restoring cursor position and modified state.
* **Terminal Display & Scrolling:** Renders file contents, `~` markers past the end of the file, vertical and horizontal scrolling for large files, and a live status bar displaying the active mode, filename, cursor position `(row, col)`, and status/error messages.
* **Command-Line Operations:** Supports `:w`, `:q`, `:wq`, and `:q!`, protecting against accidental exit when unsaved changes exist.

---

## Project Structure
```text
.
├── Makefile          # Build and test automation (-Wall -Wextra -std=c11)
├── README.md         # Project documentation
├── main.c            # Entry point, CLI argument validation, main loop, and ':' command prompt
├── editor.h          # Editor state struct, screen dimension constants, and mode/rendering declarations
├── editor.c          # Screen rendering, scrolling, cursor boundaries, and Normal/Insert mode handlers
├── buffer.h          # Dynamic 2D text buffer struct and editing operation declarations
├── buffer.c          # Dynamic file loading/saving, line splitting/joining, and character/line edits
├── history.h         # Undo/redo snapshot stack structs and history management declarations
├── history.c         # 100-level Undo/Redo implementation, Insert session grouping, and cursor restoration
├── vim_io.h          # Provided raw terminal I/O helper (unmodified)
└── tests/            # Automated test runner (run.sh) and test cases (.start, .keys, .expected)
