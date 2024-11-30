#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/fs.h>
#include <editor/string.h>
#include <util/error.h>
#include <util/fmt.h>
#include <util/misc.h>

#include <curses.h>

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

typedef struct cursor {
  unsigned int x;
  unsigned int y;
} cursor_t;

typedef struct screen {
  unsigned int width;
  unsigned int height;
  string_list_t linebuf;
  cursor_t cursor;
  /* The index of the first line shown on screen. This allows us to calculate
   * what line we are on the screen and support scrolling. */
  size_t first_line_idx;
} screen_t;

typedef struct editor {
  screen_t *screen;
  size_t current_line;
} editor_t;

void init_ncurses();
void check_args(int argc, char **argv);
status_t read_file_to_line_buffer(const char *filename,
                                  string_list_t *line_buffer);
void update(bool *should_quit);
void render_text_area(editor_t *editor);

screen_t screen = {};
editor_t editor = {.screen = &screen, .current_line = 0};

int main(int argc, char **argv) {
  check_args(argc, argv);

  string_list_t line_buffer = {.strings = NULL, .len = 0};
  if (read_file_to_line_buffer(argv[1], &line_buffer) != SUCCESS) {
    return 1;
  }

  init_ncurses();

  screen.linebuf = line_buffer;
  cursor_t cursor = {.x = 0, .y = 0};
  screen.cursor = cursor;

  /* TODO: This may be overridden if the user calls editor filename:lineNo with
   * lineNo > terminal height - 1. */
  screen.first_line_idx = 0;

  render_text_area(&editor);

  bool should_quit = false;
  while (should_quit == false) {
    update(&should_quit);
    render_text_area(&editor);
  }

  endwin();
  str_list_dealloc(&screen.linebuf);

  return 0;
}

/* Calls various setup functions for ncurses with some explanatory comments.
 * Also sets the correct width and height of the screen.
 */
void init_ncurses() {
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

  /* Set the maximum height and width of the screen/window. */
  unsigned int height = 0;
  unsigned int width = 0;
  getmaxyx(stdscr, height, width);

  screen.width = width;
  screen.height = height;
}

void check_args_command_handler(int idx, char **argv) {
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

void render_text_area(editor_t *editor) {
  screen_t *screen = editor->screen;
  unsigned int width = screen->width;
  unsigned int height = screen->height;
  string_list_t linebuf = screen->linebuf;

  // unsigned int lines_left = linebuf.len - screen->first_line_idx;

  unsigned int lines_to_print =
      ((size_t)height < linebuf.len) ? height - 1 : linebuf.len;

  /* Hide the cursor whilst drawing to the screen. */
  curs_set(0);

  /* Calculate the maximum width of the line number for the gutter. We could
   * save this later to improve performance. */
  const int base10 = 10;
  int max_lineno_width = int_width(linebuf.len, base10);

  unsigned int gutter_width = max_lineno_width + 4;
  unsigned int text_width = width - gutter_width;

  for (unsigned int screen_y = 0; screen_y < lines_to_print; screen_y++) {
    string_t *line = linebuf.strings[screen_y + screen->first_line_idx];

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
    string_t *truncated = str_fmt("%.*d | %.*s", max_lineno_width, screen_y + 1,
                                  text_width - 3, line->str);

    /* Seems pretty fatal to me. TODO: Handle this better. */
    if (truncated == NULL) {
      return;
    }

    printw("%s...", truncated->str);
    str_dealloc(truncated);

    move(screen_y + 1, 0);
    clrtoeol();
  }

  /* Move the cursor to the correct position for the start of 'typable' area.
   */
  move(screen->cursor.y, screen->cursor.x + gutter_width);
  curs_set(1);

  refresh();
}

status_t read_file_to_line_buffer(const char *filename,
                                  string_list_t *line_buffer) {
  string_t *contents = read_file_to_eof(filename);
  if (contents == NULL) {
    return NULL_PTR; // TODO: Add an enum value for file not existing.
  }

  status_t status = INVALID_ARGUMENT;
  status = str_split(contents, '\n', line_buffer);

  if (status != SUCCESS) {
    str_dealloc(contents);
    return status;
  }

  /* TODO: Store file/buffer metadata in a struct before wiping this. Note that
   * the initial file size = contents->len. */
  str_dealloc(contents);

  return SUCCESS;
}

void update(bool *should_quit) {
  int got = getch();
  string_t *current_line = screen.linebuf.strings[screen.cursor.y];

  switch (got) {
  case KEY_RESIZE:
    getmaxyx(stdscr, screen.height, screen.width);
    break;

  case ':':
    curs_set(0);
    move(screen.height - 1, 0);
    printw("cmd: ");
    move(screen.cursor.y, screen.cursor.x);
    curs_set(1);

    break;

  case KEY_LEFT:
    if (screen.cursor.x > 0) {
      screen.cursor.x--;
      break;
    }

    if (screen.cursor.x == 0 && screen.cursor.y > 0) {
      current_line =
          screen.linebuf.strings[screen.cursor.y - 1 + screen.first_line_idx];
      screen.cursor.y--;
      screen.cursor.x = (current_line->len > 1) ? current_line->len : 0;
    }
    break;

  case KEY_RIGHT:
    if (screen.cursor.x < current_line->len) {
      screen.cursor.x++;
      break;
    }

    if (screen.cursor.x == current_line->len &&
        screen.cursor.y < screen.linebuf.len - 1) {
      current_line =
          screen.linebuf.strings[screen.cursor.y + 1 + screen.first_line_idx];
      screen.cursor.y++;
      screen.cursor.x = 0;
    }

    break;

  case KEY_UP:
    if (screen.cursor.y > 0) {
      screen.cursor.y--;
    }

    current_line =
        screen.linebuf.strings[screen.cursor.y + screen.first_line_idx];

    if (screen.first_line_idx > 0 && screen.cursor.y == 0) {
      screen.first_line_idx--;
      break;
    }

    if (screen.cursor.x >= current_line->len) {
      screen.cursor.x = (current_line->len > 1) ? current_line->len : 0;
    }

    break;

  case KEY_DOWN:
    if (screen.cursor.y < screen.height - 1) {
      screen.cursor.y++;
      break;
    }

    if (screen.cursor.y == screen.height - 1 &&
        screen.linebuf.len - screen.height > screen.first_line_idx) {
      screen.first_line_idx++;
      break;
    }

    if (screen.cursor.x > current_line->len) {
      screen.cursor.x = (current_line->len > 1) ? current_line->len : 0;
      break;
    }

    break;

  case 'q':
    *should_quit = true;
    break;

  default:
    break;
  }
}
