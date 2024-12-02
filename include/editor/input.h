#ifndef _EDITOR_INPUT_H
#define _EDITOR_INPUT_H

#include <editor/editor.h>

#define KEY_ESC 27

void update(editor_t *editor, bool *should_quit);
void update_got_left(editor_t *editor);
void update_got_right(editor_t *editor);
void update_got_up(editor_t *editor);
void update_got_down(editor_t *editor);
void update_got_enter(editor_t *editor);
void update_got_esc(editor_t *editor);
void update_got_backspace(editor_t *editor);
void update_got_colon(editor_t *editor);
void update_got_char(editor_t *editor, int got, bool *should_quit);
void update_terminal_resize(editor_t *editor);

#endif