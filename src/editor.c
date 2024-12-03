#include <stdlib.h>
#include <string.h>

#include <editor/editor.h>
#include <editor/fs.h>
#include <editor/input.h>
#include <editor/render.h>
#include <util/error.h>
#include <util/fmt.h>

#include <curses.h>

/* Defined as a global variable so the cleanup function does not need an
 * instance of the editor passed in. */
editor_t *editor = NULL;

int main(int argc, char **argv) {
  check_args(argc, argv);

  cursor_t cursor = {.x = 0, .y = 0};
  /* TODO: This may be overridden if the user calls editor filename:lineNo with
   * lineNo > terminal height - 1. */
  screen_t screen = {.cursor = cursor, .first_line_idx = 0};

  string_t commandbuf = {
      .heap_allocated = false, .capacity = 0, .len = 0, .str = NULL};

  if (str_new_with_len(&commandbuf, 0) != 0) {
    return 1;
  };

  string_list_t contents = {};
  if (read_file_to_line_buffer(argv[1], &contents) != SUCCESS) {
    return 1;
  }

  string_t *base_name = str_fmt("%s", argv[1]);
  status_bar_t status_bar = {.base_name = base_name, .previous_cursor = cursor};

  /* TODO: Current line is not necessarily 0. */
  editor_t new_editor = {.screen = &screen,
                         .current_line = 0,
                         .linebuf = contents,
                         .filepath = argv[1],
                         .is_handling_command = false,
                         .commandbuf = &commandbuf,
                         .statusbar = &status_bar,
                         .mode = COMMAND,
                         .should_quit = false};

  init_ncurses(&screen);
  editor = &new_editor;

  while (editor->should_quit == false) {
    render_status_bar(editor);
    render_text_area(editor);
    update(editor);
    refresh();
  }

  clean_up();
}

/* Calls various setup functions for ncurses with some explanatory comments.
 * Also sets the correct width and height of the screen and sets up colors.
 */
void init_ncurses(screen_t *screen) {
  /* Initialises an ncurses window. This is stored in stdscr if required,
   * although I should probably store this in a variable. */
  initscr();

  /* Enable raw mode (characters are sent directly to the program, interrupt,
   * quit, suspend etc chars are not converted to signals which means I can
   * override what Ctrl-C/D/Z etc does). */
  raw();
  noecho();

  /* Enable the arrow keys for moving the cursor. Might be helpful for cretins
   * like myself who don't use Vim keybindings. */
  keypad(stdscr, TRUE);
  intrflush(stdscr, FALSE);

  /* TODO: Disable colors if the terminal doesn't support them, setting this as
   * a flag in screen struct etc. */
  /* I will lightly use colors to highlight the selected line. */
  use_default_colors();
  start_color();

  /* Creates a grey style color at index COLOR_WHITE + 1. (index 8). */
  init_color(COLOR_WHITE + 1, RGB_TO_CURSES(40), RGB_TO_CURSES(40),
             RGB_TO_CURSES(40));

  /* Initialises a pair of colors for a selected line. White on a grey
   * background. */
  init_pair(1, COLOR_WHITE, COLOR_WHITE + 1);

  /* Set the maximum height and width of the screen/window. */
  getmaxyx(stdscr, screen->height, screen->width);

  /* We don't have a use for Alt or Esc + key combos.*/
  set_escdelay(0);
}

void check_args_command_handler(int idx, char **argv) {
  // TODO: Support the default command set plus operation like a normal editor.
  const char *help =
      "Usage:\n"
      "\teditor [command | nil] [filepath]\n\n"
      "[command] may be one of the following:\n\n"
      " * create\n"
      " * copy\n"
      " * delete\n"
      " * move\n"
      " * rename\n"
      " * list\n"
      " * search\n"
      " * replace\n"
      " * append\n\n"
      "If a command is not given, then a file name is expected, "
      "with the default behaviour being to create a new buffer "
      "and create the file at [filepath] only if the user saves it.\n\n"
      "Written for the CSPP Coursework\n";

  if (strcmp(argv[idx], "--help") == 0) {
    puts(help);
    exit(0);
  }
}

void check_args(int argc, char **argv) {
  if (argc == 1) {
    puts("Please provide a file to open and/or a command! Run the command "
         "again with `--help` for a brief description of my features.");
    exit(1);
  }

  for (int i = 1; i < argc; i++) {
    check_args_command_handler(i, argv);
  }
}

/* Called before exiting. This depends on the fact that editor will stay NULL
 * until everything is initialised including ncurses. */
void clean_up() {
  if (editor == NULL) {
    return;
  }

  endwin();

  str_list_dealloc(&editor->linebuf);
  str_dealloc(editor->commandbuf);
  str_dealloc((string_t *)editor->statusbar->base_name);

  editor = NULL;
}