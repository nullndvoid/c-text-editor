#ifndef _EDITOR_EDITOR_H
#define _EDITOR_EDITOR_H

#include <editor/string.h>

/* Converts a number 0-255 to a scaled format for usage with ncurses. */
#define RGB_TO_CURSES(x) ((int)((float)x * 3.90625)) /* 1000/256 */
/* The default color for a line that is currently selected. */
#define HIGHLIGHT_LINE_COLOR_PAIR COLOR_PAIR(1)
/* The screen coordinate for the bottom of the text area. */
#define TEXT_AREA_BOTTOM_Y screen->height - 2
/* The screen coordinate for the top of the text area. */
#define TEXT_AREA_TOP_Y 0
/* The screen y-coordinate for the status bar. */
#define STATUS_BAR_Y screen->height - 1
/* The width of the command prompt. */
#define COMMAND_PROMPT_WIDTH 1
#define COMMAND_PROMPT ":"
#define GUTTER_WIDTH 4

/* This represents where the cursor should be drawn on the screen. */
typedef struct cursor {
  unsigned int x;
  unsigned int y;
} cursor_t;

/* Represents the screen we are drawing to and its state. */
typedef struct screen {
  /* The width of the screen in cells. */
  unsigned int width;
  /* The height of the screen in cells. */
  unsigned int height;
  /* Where the cursor should be drawn on the screen. */
  cursor_t cursor;
  /* The index of the first line shown on screen. This allows us to calculate
   * what line we are on the screen and support scrolling. */
  size_t first_line_idx;
} screen_t;

/* The mode the editor is in. */
typedef enum __attribute__((__packed__)) mode { NORMAL, COMMAND } editor_mode_t;

typedef struct status_bar {
  /* The base name of the file being edited. */
  const string_t *base_name;
  /* Set when user enters command mode to store the previous cursor position. */
  cursor_t previous_cursor;
} status_bar_t;

/* Represents the overall state of the editor. */
typedef struct editor {
  /* A pointer to the screen struct. */
  screen_t *screen;
  /* A list of lines in the file being edited. */
  string_list_t linebuf;
  /* The path to the file being edited. Used on save. */
  const char *filepath;
  /* The line number of the currently selected line. */
  size_t current_line;
  /* A buffer for the command being entered. */
  string_t *commandbuf;
  /* A pointer to the status bar struct. */
  status_bar_t *statusbar;
  int gutter_width;
  /* True if a command is being entered, otherwise we will render the default
   * UI for the status bar.
   */
  bool is_handling_command;
  bool should_quit;
  /* The mode the editor is in. */
  editor_mode_t mode;
} editor_t;

/* Initialises ncurses and sets up the screen. */
void init_ncurses(screen_t *screen);
void check_args(int argc, char **argv);
status_t read_file_to_line_buffer(const char *filename,
                                  string_list_t *line_buffer);

/* Called on exit. If a fatal error occurs, this will run there. */
void clean_up();
#endif