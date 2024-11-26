#include "util/vec.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include <editor/fs.h>
#include <editor/piece_table.h>
#include <editor/string.h>
#include <util/fmt.h>

#include <curses.h>

int main(int argc, char **argv) {
  if (argc == 1) {
    puts("Please provide a file to open!");
    exit(1);
  }

  /* Initialises an ncurses window. This is stored in stdscr if required,
   * although I should probably store this in a variable. */
  WINDOW *editor_window = initscr();

  /* Enable raw mode (characters are sent directly to the program, interrupt,
   * quit, suspend etc chars are not converted to signals which means I can
   * override what Ctrl-C/D/Z etc does). */
  raw();

  /* Enable the arrow keys for moving the cursor. Might be helpful for cretins
   * like myself who don't use Vim keybindings. */
  keypad(editor_window, TRUE);

  string_t *contents = read_file_to_eof(argv[1]);
  if (contents == NULL) {
    exit(1);
  }

  error_t pt_status;
  pt_buffers_t bufs = {};

  pt_status = ptb_init(&bufs, contents);
  if (pt_status != SUCCESS) {
    exit(1);
  }

  printw("%s\n", contents->str);
  refresh();
  getch();
  endwin();

  str_dealloc_heap(contents);

  pt_status = ptb_deinit(&bufs);
  if (pt_status != SUCCESS) {
    exit(1);
  }

  vec_t test = {};
  vec_status_t vec_status;

  vec_status = vec_new(&test, sizeof(size_t), 8);
  if (vec_status != SUCCESS) {
    exit(1);
  }

  VEC_APPEND(&test, 21);

  return 0;
}
