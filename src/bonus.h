#ifndef BONUS_H
#define BONUS_H

#include "editor.h"

/* Handles one key in any mode and remembers changes for '.'. */
void bonus_dispatch(Editor *ed, int key);
/* 0 $ gg G w b n yy p */
void bonus_key(Editor *ed, int key);
/* Plain text search (no regular expressions). "" repeats the last one. */
void bonus_search(Editor *ed, const char *pattern);
void bonus_set_register(Editor *ed, const char *text, size_t len, int linewise);
void bonus_free(Editor *ed);

#endif
