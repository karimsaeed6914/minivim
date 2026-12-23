# minivim
Programming 1 Final Project
# Mini-Vim

A lightweight, modal terminal text editor written in C (`-std=c11`), built as the final course project for **CS221: Computer Programming 1** at the **Faculty of Engineering, Alexandria University** (Computer and Systems Engineering Department).

## Team & Supervision
* **Authors:** Karim Saeed, Saleh Mohamed
* **Instructor:** Prof. Dr. Marwan Torki
* **Teaching Assistant:** Eng. Karim Alaa

---

## Overview
**Mini-Vim** replicates core Vim behavior inside the terminal without external TUI libraries (such as `ncurses`), using only the C standard library and the provided `vim_io.h` terminal helper. It supports dynamic file loading and saving for arbitrarily large files, Normal and Insert modes, multi-step Undo/Redo, and vertical viewport scrolling.

## Features
* **Dynamic Text Buffer:** Handles files with any number of lines and lines exceeding 200 characters without data truncation.
* **Modal Editing:** Seamless switching between **Normal Mode** and **Insert Mode**, matching Vim's cursor boundary rules.
* **Undo & Redo History:** Supports at least 100 steps of `u` (Undo) and `Ctrl-R` (Redo), grouping entire Insert mode sessions as single undoable actions and restoring cursor position and modified state.
* **Terminal Display & Scrolling:** Renders file contents, `~` markers past the end of the file, vertical scrolling for tall files, and a live status bar displaying the active mode, filename, cursor position `(row, col)`, and status/error messages.
* **Command-Line Operations:** Supports `:w`, `:q`, `:wq`, and `:q!`, protecting against accidental exit when unsaved changes exist.

---

## Project Structure
```text
.
├── Makefile          # Build configuration (-Wall -Wextra -std=c11)
├── README.md         # Project documentation
├── vim_io.h          # Provided raw terminal I/O helper (unmodified)
├── src/              # Modular .c and .h source files
└── tests/            # Automated keystroke scripts, input files, and expected outputs
