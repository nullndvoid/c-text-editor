#include "editor/pager.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/changelog.h>
#include <editor/commands.h>
#include <editor/fs.h>
#include <util/error.h>
#include <util/fmt.h>
#include <util/misc.h>

/* Used in a lookup table to map strings to command types based on extraneous
 * arguments. */
typedef struct {
  char *command;
  command_type_t val;
  /* Excluding argv[0] and argv[1]. */
  int extra_args;
} t_str_lookup;

static t_str_lookup str_lookup[] = {
    {"help", HELP, 0},          {"create", CREATE, 1},
    {"show", SHOW, 1},          {"copy", COPY, 2},
    {"delete", DELETE, 1},      {"append", APPEND_LINE, 1},
    {"delete", DELETE_LINE, 2}, {"show", SHOW_LINE, 2},
    {"insert", INSERT_LINE, 2}, {"changelog", CHANGELOG, 0},
};

#define N_KEYS sizeof(str_lookup) / sizeof(t_str_lookup)

/* Searches the lookup table for the correct command type. */
command_type_t get_type(int argc, char **argv) {
  for (uint i = 0; i < N_KEYS; i++) {
    /* No command given. Give some error. */
    if (argc == 1) {
      break;
    }

    t_str_lookup *command = &str_lookup[i];
    if (strcmp(command->command, argv[1]) == 0) {
      /* Filters duplicate keys based on extra arg number given e.g.
      `delete (file) vs delete (file) (line)`.*/
      if (argc != command->extra_args + 2) {
        continue;
      }

      return command->val;
    }
  }

  return ERROR;
}

/* Returns a command struct with the correct type and arguments. */
command_t get_command(int argc, char **argv) {
  command_args_t args = {};
  command_t cmd = {};
  copy_op_t copy_op;
  line_op_t line_op;

  if (argc == 4) {
    copy_op = (copy_op_t){.src = argv[2], .dest = argv[3]};
    line_op = (line_op_t){.filename = argv[2], .lineno = atoi(argv[3])};
  } else if (argc == 3) {
    /* The line number should be appended so we should not provide a line
     * number. */
    line_op = (line_op_t){.filename = argv[2], .lineno = 0};
  }

  command_type_t type = get_type(argc, argv);

  switch (type) {
  case ERROR:
    args.null_op = NULL;
    break;

  case HELP:
    args.null_op = NULL;
    break;

  case CHANGELOG:
    args.null_op = NULL;
    break;

  case CREATE:
    args.file_op = argv[2];
    break;

  case COPY:
    args.copy_op = copy_op;
    break;

  case DELETE:
    args.file_op = argv[2];
    break;

  case SHOW:
    args.file_op = argv[2];
    break;

  default:
    args.line_op = line_op;
    break;
  }

  cmd.type = type;
  cmd.args = args;

  return cmd;
}

status_t delete_command(char *filename) {
  status_t ret = delete_file(filename);

  if (ret != SUCCESS) {
    return ret;
  }

  change_t change = {.type = DELETE,
                     .filename = filename,
                     .line_no_affected = 0,
                     .post_line_no = 0};

  ret = write_change_to_file(".changelog", change);

  return ret;
}

status_t create_command(char *filename) {
  status_t ret = create_file(filename);

  if (ret != SUCCESS) {
    return ret;
  }

  /* Do not track the changelog file. */
  if (strcmp(filename, ".changelog") == 0) {
    return SUCCESS;
  }

  change_t change = {.type = CREATE,
                     .filename = filename,
                     .line_no_affected = 0,
                     .post_line_no = 0};

  ret = write_change_to_file(".changelog", change);

  return ret;
}

status_t append_line(line_op_t line_op) {
  string_t *line = str_fmt("");
  if (line == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  string_list_t line_buffer = {};

  status_t ret = read_file_to_line_buffer(line_op.filename, &line_buffer);
  if (ret != SUCCESS) {
    return ret;
  }

  uint n_lines = line_buffer.len;
  str_list_dealloc(&line_buffer);

  ret = read_line_from_file("/dev/stdin", line, 0);
  if (ret != SUCCESS) {
    return ret;
  }

  FILE *file = fopen(line_op.filename, "a");
  if (file == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for writes (appends) at `%s`. Why: `%s`",
            line_op.filename, error);

    return FILE_WRITE_FAILED;
  }

  int written = fputs(line->str, file);
  if (written < 0) {
    err_log("Could not write to file at `%s`. Why: `%s`", line_op.filename,
            strerror(errno));

    return FILE_WRITE_FAILED;
  }

  file_close(line_op.filename, file);

  change_t change = {.type = APPEND_LINE,
                     .filename = line_op.filename,
                     .line_no_affected = n_lines,
                     .post_line_no = (line->str[line->len - 1] == '\n')
                                         ? n_lines + 1
                                         : n_lines};

  ret = write_change_to_file(".changelog", change);

  return ret;
}

/* Inserts a line into a file at a specified line number. */
status_t insert_line(line_op_t line_op, uint64_t line_no) {
  string_list_t line_buffer = {};

  status_t ret = read_file_to_line_buffer(line_op.filename, &line_buffer);

  if (ret != SUCCESS) {
    return ret;
  }

  if (line_op.lineno > line_buffer.len) {
    err_log("Warning: Invalid line number was past the end of the file", "");

    return INVALID_ARGUMENT;
  }

  string_t *line = str_fmt("");
  if (line == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  ret = read_line_from_file("/dev/stdin", line, 0);
  if (ret != SUCCESS) {
    return ret;
  }

  /* A little messy but `skip_me = 0` if we want to append '\n' in
   * `save_lines_to_file`. */
  uint64_t skip_me = false;

  /* We should not skip currently occupied lines. i.e. if line 1 has some
   * content, shift remaining content to line 2. */
  if (line_buffer.strings[line_no - 1]->len == 0) {
    if (line->str[line->len - 1] != '\n' || line->str[0] == '\n') {
      err_log("%s", line_buffer.strings[line_no - 1]->str);
      skip_me = line_no;
    }
  }

  ret = str_list_insert(&line_buffer, line_no - 1, line);

  if (ret != SUCCESS) {
    str_dealloc(line);
    str_list_dealloc(&line_buffer);

    err_log("Something went wrong while inserting line at line num %d. Error "
            "code: %d.",
            line_no, ret);

    return ret;
  }

  ret = save_lines_to_file(&line_buffer, line_op.filename, skip_me);
  if (ret != SUCCESS) {
    str_list_dealloc(&line_buffer);

    err_log("Something went wrong while writing lines to file. Error code: %d. "
            "Why: `%s.`",
            ret, strerror(errno));

    return ret;
  }

  change_t change;

  change = (change_t){.type = INSERT_LINE,
                      .filename = line_op.filename,
                      .line_no_affected = line_no,
                      .post_line_no = line_buffer.len};

  ret = write_change_to_file(".changelog", change);
  str_list_dealloc(&line_buffer);

  if (ret != SUCCESS) {
    return ret;
  }

  return SUCCESS;
}

status_t delete_line(line_op_t line_op) {
  string_list_t contents = {};
  status_t ret = read_file_to_line_buffer(line_op.filename, &contents);

  if (ret != SUCCESS) {
    err_log("Could not read file to line buffer. Line could not be deleted, "
            "reason: %d",
            ret);

    return ret;
  }

  if (line_op.lineno > contents.len) {
    err_log("Invalid line number. Line could not be deleted.", "");

    return INVALID_ARGUMENT;
  }

  ret = str_list_delete(&contents, line_op.lineno - 1);
  if (ret != SUCCESS) {
    str_list_dealloc(&contents);

    err_log("Something went wrong while deleting line at line num %d. Error "
            "code: %d.",
            line_op.lineno, ret);

    return ret;
  }

  ret = save_lines_to_file(&contents, line_op.filename, line_op.lineno);
  if (ret != SUCCESS) {
    str_list_dealloc(&contents);

    err_log("Something went wrong while writing lines to file. Error code: %d. "
            "Why: `%s.`",
            ret, strerror(errno));

    return ret;
  }

  return SUCCESS;
}

status_t show_line(line_op_t line_op) {
  string_list_t lines = {};

  status_t ret = read_file_to_line_buffer(line_op.filename, &lines);

  if (ret != SUCCESS) {
    err_log("Could not read file to line buffer. Line could not be shown, "
            "reason: %d",
            ret);

    return ret;
  }

  if (line_op.lineno > lines.len || line_op.lineno < 1) {
    err_log("Invalid line number. Line could not be shown.", "");

    return INVALID_ARGUMENT;
  }

  string_t *line = lines.strings[line_op.lineno - 1];
  printf("%s", line->str);

  return SUCCESS;
}

status_t line_command(command_t cmd) {
  line_op_t line_op = cmd.args.line_op;

  switch (cmd.type) {
  case APPEND_LINE:
    printf("Enter a line to append to %s (you may hit Ctrl-D to terminate or a "
           "newline if you want this to be appended.):\n",
           cmd.args.line_op.filename);
    return append_line(line_op);
  case DELETE_LINE:
    return delete_line(line_op);
  case SHOW_LINE:
    return show_line(line_op);
  case INSERT_LINE:
    printf("Enter a line to insert into %s at line %ld (You may hit Ctrl-D to "
           "terminate a line early, or a newline if you want this to be "
           "appended. For a blank line, just hit ENTER.):\n",
           line_op.filename, line_op.lineno);
    return insert_line(cmd.args.line_op, cmd.args.line_op.lineno);
  default:
    return INVALID_ARGUMENT;
  }
}

void help_command() {
  const char *HELP = "editor usage: editor [command] [args]\n\n"
                     "commands:\n\n"
                     "help\n"
                     "changelog\n\n"
                     "create <filename>\n"
                     "copy <src> <dest>\n"
                     "delete <filename>\n"
                     "show <filename>\n"
                     "append <filename>\n"
                     "delete <filename> <line>\n"
                     "show <filename> <line>\n"
                     "insert <filename> <line>\n\n"
                     "Appending or inserting a line will take input from stdin "
                     "until a newline or Ctrl-D is encountered.";
  fprintf(stderr, "%s\n", HELP);
}

void changelog_command() {
  changes_t changes = {};
  parse_file_to_changes(".changelog", &changes);

  if (changes.len == 0) {
    printf("The changelog is empty right now.\n");
    return;
  }

  for (uint i = 0; i < changes.len; i++) {
    change_t change = changes.changes[i];
    printf("Changed \"%s\" with operation type %s", change.filename,
           get_command_str(change.type));

    if (change.line_no_affected == 0) {
      printf("\n");
      continue;
    }

    printf(" at line: %ld. New line count is: %ld\n", change.line_no_affected,
           change.post_line_no);
  }

  free(changes.changes);
}

status_t copy_command(copy_op_t copy_op) {
  status_t ret = copy_file(copy_op.src, copy_op.dest);

  if (ret != SUCCESS) {
    return ret;
  }

  change_t change = {.type = CREATE,
                     .filename = copy_op.dest,
                     .line_no_affected = 0,
                     .post_line_no = 0};

  ret = write_change_to_file(".changelog", change);

  return ret;
}

void update_termsize(screen_t *screen) {
  uint height;
  uint width;
  getmaxyx(stdscr, height, width);

  /* Prevents cutting off the current line by instead shifting first_line_idx
   * if needed. */
  if (height < screen->height &&
      screen->first_line_idx < screen->lines->len - 1 - height) {
    screen->first_line_idx++;
  }

  if (height > screen->height && screen->first_line_idx > 0) {
    screen->first_line_idx--;
  }

  screen->height = height;
  screen->width = width;

  clear();
}

void update_down(screen_t *screen) {
  string_t *bottom_line =
      screen->lines->strings[-1 + screen->height + screen->first_line_idx];

  if (bottom_line == screen->lines->strings[screen->lines->len - 1]) {
    return;
  }

  screen->first_line_idx++;
}

void update_up(screen_t *screen) {
  if (screen->first_line_idx > 0) {
    screen->first_line_idx--;
  }
}

status_t show_command(char *filename) {
  // string_list_t contents = {};
  // status_t ret = read_file_to_line_buffer(filename, &contents);

  // if (ret != SUCCESS) {
  //   return ret;
  // }

  // int max_int_width =
  //     int_width(contents.len, 10); /* NOLINT(readability-*) (base 10 is
  //                                     regarded as a magic number.) */

  // for (uint i = 0; i < contents.len; i++) {
  //   printf("%*d | %s\n", max_int_width, i + 1, contents.strings[i]->str);
  // }

  string_list_t contents = {};
  status_t ret = read_file_to_line_buffer(filename, &contents);

  if (ret != SUCCESS) {
    return ret;
  }

  screen_t screen = {
      .lines = &contents, .first_line_idx = 0, .should_quit = false};

  init_pager(&screen);

  while (!screen.should_quit) {
    refresh_pager(&screen);

    int got = getch();

    switch (got) {

    case KEY_UP:
      update_up(&screen);
      break;

    case KEY_DOWN:
      update_down(&screen);
      break;

    case 'q':
      screen.should_quit = true;
      break;

    case KEY_RESIZE:
      update_termsize(&screen);
      break;
    }
  }

  close_pager(&screen);

  return SUCCESS;
}
