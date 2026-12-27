#ifndef BONUS_H
#define BONUS_H

#include "editor.h"

void bonus_dispatch(Editor *ed, int key);
void bonus_key(Editor *ed, int key);
void bonus_search(Editor *ed, const char *pattern);
void bonus_set_register(Editor *ed, const char *text, size_t len, int linewise);
void bonus_free(Editor *ed);

#endif
