#include <editor/editor.h>
#include <editor/render.h>
#include <editor/string.h>
#include <util/fmt.h>
#include <util/misc.h>

#include <curses.h>

void render_text_area(editor_t *editor) {
  screen_t *screen = editor->screen;
  unsigned int width = screen->width;
  unsigned int height = screen->height;
  string_list_t linebuf = editor->linebuf;

  /* Print enough lines to fill the screen, leaving room for the status bar. */
  unsigned int total_lines_to_draw =
      linebuf.len - editor->screen->first_line_idx;
  unsigned int lines_to_print = min(total_lines_to_draw, height - 1);

  if (total_lines_to_draw < height) {
    lines_to_print = total_lines_to_draw;
  }

  /* Hide the cursor whilst drawing to the screen. */
  curs_set(0);

  /* Calculate the maximum width of the line numbers for the gutter to pad to
   * correct width. We could save this later to improve performance. */
  int max_lineno_width =
      int_width(linebuf.len, 10); /* NOLINT(readability-magic-numbers) */

  unsigned int gutter_width = max_lineno_width + GUTTER_WIDTH;
  unsigned int text_width = width - gutter_width;
  editor->gutter_width = gutter_width;

  for (unsigned int screen_y = 0; screen_y < lines_to_print; screen_y++) {
    string_t *line = linebuf.strings[screen_y + screen->first_line_idx];

    /* Highlight the selected line. */
    if (screen_y == screen->cursor.y) {
      move(screen_y, 1);
      string_t *selected_line_num = str_fmt(
          "%*ld", max_lineno_width, screen_y + 1 + screen->first_line_idx);

      attron(A_BOLD | HIGHLIGHT_LINE_COLOR_PAIR);
      addstr(selected_line_num->str);
      attroff(A_BOLD);
      str_dealloc(selected_line_num);
      printw(" | %-*s\n", text_width, line->str);
      attroff(HIGHLIGHT_LINE_COLOR_PAIR);

      continue;
    }

    /* If the line is less than the width of the terminal, print it. */
    if (line->len <= text_width) {
      move(screen_y, 1);
      printw("%*ld | %s\n", max_lineno_width,
             screen_y + 1 + screen->first_line_idx, line->str);
      continue;
    }

    /* If the line is longer than the width of the terminal, print the first
     * 'width' characters of the line, then print a '...' to indicate that the
     * line has been truncated. */
    move(screen_y, 1);
    string_t *truncated = str_fmt("%*ld | %.*s", max_lineno_width,
                                  screen_y + 1 + screen->first_line_idx,
                                  text_width - 3, line->str);

    /* Seems pretty fatal to me. TODO: Handle this better. */
    if (truncated == NULL) {
      return;
    }

    printw("%s...", truncated->str);
    str_dealloc(truncated);

    /* Sometimes some chars are drawn to the next line so we clear it as it will
     * be redrawn next iteration regardless. */
    move(screen_y + 1, 0);
    clrtoeol();
  }

  /* Move the cursor to the correct position for the start of 'typable' area.
   */
  if (editor->is_handling_command) {
    move(STATUS_BAR_Y, screen->cursor.x + COMMAND_PROMPT_WIDTH);
  } else {
    move(screen->cursor.y, screen->cursor.x + gutter_width);
  }
  curs_set(1);
}

void render_status_bar(editor_t *editor) {
  curs_set(0);

  status_bar_t *status_bar = editor->statusbar;
  screen_t *screen = editor->screen;

  move(STATUS_BAR_Y, 0);
  clrtoeol();

  move(STATUS_BAR_Y, screen->width - int_width(editor->current_line, 10) -
                         status_bar->base_name->len -
                         int_width(editor->screen->cursor.x, 10) - 13);
  printw("[%c] ", editor->mode == NORMAL ? 'N' : 'C');
  printw("[ %ld:%d | %s ]", editor->current_line + 1, editor->screen->cursor.x,
         status_bar->base_name->str);

  if (editor->is_handling_command == false) {
    return;
  }

  move(STATUS_BAR_Y, 0);

  /* If the command buffer is not empty, print it. */
  if (editor->commandbuf->str != NULL) {
    printw("%s%s", COMMAND_PROMPT, editor->commandbuf->str);
  } else {
    printw("%s", COMMAND_PROMPT);
  }

  curs_set(1);
}
