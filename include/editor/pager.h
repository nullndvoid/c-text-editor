#ifndef _EDITOR_PAGER_H
#define _EDITOR_PAGER_H

#include <stdio.h>
#include <stdlib.h>

#include <ncurses.h>

#include <editor/string.h>
#include <sys/types.h>

/* Represents the screen state. */
typedef struct {
  string_list_t *lines;
  uint width;
  uint height;
  uint first_line_idx;
  bool should_quit;
} screen_t;

/* Initialises ncurses and draws the text to the screen. */
void init_pager(screen_t *screen);

/* Draws the text to the screen. */
void refresh_pager(screen_t *screen);

/* Closes ncurses and deallocates any allocated memory. */
void close_pager(screen_t *screen);

#endif