#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    {"insert", INSERT_LINE, 2},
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

status_t delete_command(char *filename) { return delete_file(filename); }

status_t create_command(char *filename) { return create_file(filename); }

/* Inserts a line into a file at a specified line number. If the line_no = 0,
 * then the line is appended instead. */
status_t insert_line(line_op_t line_op, uint64_t line_no) {
  string_list_t line_buffer = {};

  status_t ret = read_file_to_line_buffer(line_op.filename, &line_buffer);

  if (ret != SUCCESS) {
    return ret;
  }

  uint64_t line_num = line_no;

  if (line_op.lineno > line_buffer.len) {
    err_log("Warning: Invalid line number was past the end of the file so your "
            "line will be appended to the end of the file instead.",
            "");

    line_num = 0;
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
  if (line_buffer.strings[line_num - 1]->len == 0) {
    if (line->str[line->len - 1] != '\n' || line->str[0] == '\n') {
      err_log("%s", line_buffer.strings[line_num - 1]->str);
      skip_me = line_num;
    }
  }

  /* Append mode. */
  if (line_num == 0) {
    ret = str_list_insert(&line_buffer, line_buffer.len - 1, line);
  } else {
    ret = str_list_insert(&line_buffer, line_num - 1, line);
  }

  if (ret != SUCCESS) {
    str_dealloc(line);
    str_list_dealloc(&line_buffer);

    err_log("Something went wrong while inserting line at line num %d. Error "
            "code: %d.",
            line_num, ret);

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

  str_list_dealloc(&line_buffer);

  return SUCCESS;
}

/* Appends a line to the end of a file. If you would like to terminate the line
 * without the newline, just hit Ctrl-D or otherwise send EOF to stdin. */
status_t append_line(line_op_t line_op) { return insert_line(line_op, 0); }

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
  string_t *line = str_fmt("");
  if (line == NULL) {
    err_log("Could not allocate memory for your line.", "");

    return MEMORY_ALLOCATION_FAILED;
  }

  status_t ret = read_line_from_file(line_op.filename, line, line_op.lineno);

  if (ret != SUCCESS) {
    err_log("Could not read line from file. Reason: %d", ret);

    return ret;
  }

  printf("%*s\n",
         int_width(line_op.lineno, 10), /* NOLINT(readability-magic-numbers) */
         line->str);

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
                     "create <filename>\n"
                     "copy <src> <dest>\n"
                     "delete <filename>\n"
                     "show <filename>\n"
                     "help\n"
                     "append <filename> <line>\n"
                     "delete <filename> <line>\n"
                     "show <filename> <line>\n"
                     "insert <filename> <line>\n\n"
                     "Appending or inserting a line will take input from stdin "
                     "until a newline.";
  fprintf(stderr, "%s\n", HELP);
}

status_t copy_command(copy_op_t copy_op) {
  return copy_file(copy_op.src, copy_op.dest);
}

/* TODO: Output with a paging system. */
status_t show_command(char *filename) {
  string_list_t contents = {};
  status_t ret = read_file_to_line_buffer(filename, &contents);

  if (ret != SUCCESS) {
    return ret;
  }

  int max_int_width =
      int_width(contents.len, 10); /* NOLINT(readability-*) (base 10 is
                                      regarded as a magic number.) */

  for (uint i = 0; i < contents.len; i++) {
    printf("%*d | %s\n", max_int_width, i + 1, contents.strings[i]->str);
  }

  return SUCCESS;
}
