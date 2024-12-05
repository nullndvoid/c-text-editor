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

  uint offset_y = 0;
  uint first_line_idx = screen->first_line_idx;
  uint available_width = screen->width - gutter_width - 4;

  for (uint i = 0; i < lines_to_print; i++) {
    string_t *line = lines->strings[i + screen->first_line_idx];

    /* Wrap lines that are too long. */
    if (line->len > available_width) {
      offset_y++;

      string_list_t out = {};
      status_t ret = str_chunks(line, available_width, &out);

      mvprintw(i, 0, "%*d |", max_line_num_width, i + 1 + first_line_idx);
      mvprintw(i, gutter_width - 1, "%s\n", out.strings[0]->str);

      if (ret != SUCCESS) {
        return;
      }

      for (uint j = 1; j < out.len; j++) {
        mvprintw(i + j, gutter_width - 1, "%s\n", out.strings[j]->str);
      }

      continue;
    }

    mvprintw(i + offset_y, 0, "%*d | %s\n", max_line_num_width,
             i + 1 + first_line_idx, line->str);
  }

  clrtoeol();
}