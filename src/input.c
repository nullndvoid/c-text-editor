#include <editor/editor.h>
#include <editor/input.h>
#include <util/misc.h>

#include <curses.h>
#include <stdio.h>
#include <string.h>

void update(editor_t *editor, bool *should_quit) {
  int got = getch();

  switch (got) {
  case KEY_RESIZE:
    update_terminal_resize(editor);
    break;

  case ':':
    if (editor->mode == COMMAND) {
      update_got_colon(editor);
    }
    break;

  case KEY_ESC:
    update_got_esc(editor);
    break;

  case KEY_LEFT:
    update_got_left(editor);
    break;

  case KEY_RIGHT:
    update_got_right(editor);
    break;

  case KEY_UP:
    update_got_up(editor);
    break;

  case KEY_DOWN:
    update_got_down(editor);
    break;

  default:
    // TODO: Handle 'all' other key presses.
    update_got_char(editor, got, should_quit);
    break;
  }
}

void update_terminal_resize(editor_t *editor) {
  screen_t *screen = editor->screen;
  unsigned int height;
  unsigned int width;
  getmaxyx(stdscr, height, width);

  /* Prevents cutting off the current line by instead shifting first_line_idx
   * if needed. */
  if (height < screen->height &&
      editor->current_line == screen->first_line_idx + TEXT_AREA_BOTTOM_Y) {
    screen->first_line_idx++;
    screen->cursor.y--;
  }

  screen->height = height;
  screen->width = width;

  clear();
}

void update_got_left(editor_t *editor) {
  screen_t *screen = editor->screen;

  if (editor->is_handling_command) {
    /* We have to add one because of zero based indexing. */
    if (screen->cursor.x - COMMAND_PROMPT_WIDTH + 1 >= 1) {
      screen->cursor.x--;
      return;
    }

    return;
  }

  string_t **lines = editor->linebuf.strings;
  size_t current_y = screen->cursor.y + screen->first_line_idx;

  if (screen->cursor.x > 0) {
    screen->cursor.x--;
    return;
  }

  if (screen->cursor.y > 0 && screen->cursor.x == 0) {
    screen->cursor.y--;
    screen->cursor.x = lines[current_y - 1]->len;
  }
}

void update_got_right(editor_t *editor) {
  screen_t *screen = editor->screen;

  if (editor->is_handling_command) {
    if (screen->cursor.x + COMMAND_PROMPT_WIDTH <= editor->commandbuf->len) {
      screen->cursor.x++;
      return;
    }

    return;
  }

  string_t **lines = editor->linebuf.strings;
  size_t current_y = screen->cursor.y + screen->first_line_idx;
  uint64_t line_len = (lines[current_y]->len == 0) ? 1 : lines[current_y]->len;

  if (screen->cursor.x < line_len - 1) {
    screen->cursor.x++;
    return;
  }

  /* When at the end of the last line, we can't move to the next line. */
  if (editor->linebuf.len < current_y + 1) {
    return;
  }

  screen->cursor.x = 0;

  /* When at the bottom of the screen, we can move to the next line.
   */
  if (screen->cursor.y == TEXT_AREA_BOTTOM_Y) {
    screen->first_line_idx++;
    editor->current_line = current_y + 1;
    return;
  }

  if (current_y < editor->linebuf.len - 1) {
    screen->cursor.y++;
    editor->current_line = current_y + 1;
  }
}

void update_got_up(editor_t *editor) {
  /* TODO: Add a queue or something to save history. */
  if (editor->is_handling_command) {
    return;
  }

  screen_t *screen = editor->screen;
  string_t **lines = editor->linebuf.strings;
  size_t current_y = screen->cursor.y + screen->first_line_idx;

  if (current_y == 0) {
    return;
  }

  screen->cursor.x = lines[current_y - 1]->len;

  editor->current_line = current_y - 1;

  if (screen->cursor.y == TEXT_AREA_TOP_Y) {
    screen->first_line_idx--;
    return;
  }

  screen->cursor.y--;
}

void update_got_down(editor_t *editor) {
  if (editor->is_handling_command) {
    return;
  }

  screen_t *screen = editor->screen;
  size_t current_y = screen->cursor.y + screen->first_line_idx;

  /* We can't go past the end of the file. */
  if (current_y == editor->linebuf.len - 1) {
    return;
  }

  screen->cursor.x = 0;
  editor->current_line = current_y + 1;

  if (screen->cursor.y == TEXT_AREA_BOTTOM_Y) {
    screen->first_line_idx++;

    return;
  }

  screen->cursor.y++;
}

// void update_got_backspace(editor_t *editor) {}

void update_got_colon(editor_t *editor) {
  if (editor->is_handling_command == false) {
    editor->is_handling_command = true;
    /* Save the current cursor position to restore later. */
    editor->statusbar->previous_cursor = editor->screen->cursor;
    editor->screen->cursor.x = COMMAND_PROMPT_WIDTH - 1;
  }
}

void update_got_char(editor_t *editor, int got, bool *should_quit) {
  screen_t *screen = editor->screen;

  if (editor->is_handling_command) {
    /* TODO: Submit the command. */
    if (got == '\n') {
      if (strcmp("q", editor->commandbuf->str) == 0) {
        *should_quit = true;
        return;
      }

      editor->is_handling_command = false;
      str_clear(editor->commandbuf);
      screen->cursor = editor->statusbar->previous_cursor;
      return;
    }

    if (str_append_char(editor->commandbuf, got) != 0) {
      fprintf(
          stderr,
          "Failed to insert char into the command buffer at index %d. Exiting.",
          screen->cursor.x - COMMAND_PROMPT_WIDTH);
      *should_quit = true;
    }

    screen->cursor.x++;
    return;
  }

  string_t *line = editor->linebuf.strings[editor->current_line];
  str_append_char(line, got);
}

void update_got_esc(editor_t *editor) {
  screen_t *screen = editor->screen;

  if (editor->mode == NORMAL) {
    editor->mode = COMMAND;
  } else {
    editor->mode = NORMAL;
  }

  if (editor->is_handling_command) {
    editor->is_handling_command = false;
    str_clear(editor->commandbuf);
    screen->cursor = editor->statusbar->previous_cursor;
  }
}