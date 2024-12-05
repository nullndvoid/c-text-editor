#include "util/fmt.h"
#include <curses.h>

#include <editor/fs.h>
#include <editor/pager.h>
#include <stdbool.h>
#include <util/misc.h>

#define GUTTER_WIDTH 4

void init_pager(screen_t *screen) {
  initscr();

  keypad(stdscr, true);
  intrflush(stdscr, true);

  raw();
  noecho();

  curs_set(0);

  getmaxyx(stdscr, screen->height, screen->width);
}

void close_pager(screen_t *screen) {
  str_list_dealloc(screen->lines);
  endwin();
}

void refresh_pager(screen_t *screen) {
  string_list_t *lines = screen->lines;

  int max_line_num_width = int_width(lines->len, 10); // NOLINT(readability-*)

  /* Calculate the number of lines to print on screen. */
  uint total_lines_to_draw = lines->len - screen->first_line_idx;
  uint lines_to_print = min(total_lines_to_draw, screen->height - 1);

  uint gutter_width = GUTTER_WIDTH + max_line_num_width;

  uint first_line_idx = screen->first_line_idx;
  uint available_width = screen->width - gutter_width - 4;
  uint should_skip_n_lines = 0;
  bool prev_line_was_wrapped = false;
  string_t *end_of_wrapped_line;

  for (uint i = 0; i < lines_to_print; i++) {
    string_t *line = lines->strings[i + screen->first_line_idx];

    /* Wrap lines that are too long. */
    if (line->len > available_width) {
      string_list_t out = {};
      status_t ret = str_chunks(line, available_width, &out);

      if (ret != SUCCESS) {
        return;
      }

      should_skip_n_lines += out.len - 1;

      mvprintw(i, 0, "%*d |", max_line_num_width, i + 1 + first_line_idx);
      mvprintw(i, gutter_width - 1, "%s", out.strings[0]->str);

      for (uint j = 1; j < out.len; j++) {
        move(i + j, GUTTER_WIDTH - 1);
        clrtoeol();
        printw("| %s", out.strings[j]->str);
      }

      end_of_wrapped_line = out.strings[out.len - 1];
      prev_line_was_wrapped = true;

      continue;
    }

    if (prev_line_was_wrapped) {
      move(i + should_skip_n_lines - 1, gutter_width - 1);
      clrtoeol();
      printw("%s", end_of_wrapped_line->str);
      prev_line_was_wrapped = false;
    }

    mvprintw(i + should_skip_n_lines, 0, "%*d | %s\n", max_line_num_width,
             i + 1 + first_line_idx, line->str);
  }

  clrtoeol();
}