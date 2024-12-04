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

typedef struct {
  command_type_t type;
  const char *name;
} command_to_str_t;

/* Maps command types to strings. Lookup table. */
const static command_to_str_t command_to_str[] = {
    {CREATE, "create"},           {COPY, "copy"},
    {DELETE, "delete"},           {SHOW, "show"},
    {APPEND_LINE, "append line"}, {DELETE_LINE, "delete line"},
    {SHOW_LINE, "show line"},     {INSERT_LINE, "insert line"},
};

const static size_t N_COMMANDS =
    sizeof(command_to_str) / sizeof(command_to_str[0]);

const char *get_command_str(command_type_t type) {
  for (size_t i = 0; i < N_COMMANDS; i++) {
    if (command_to_str[i].type == type) {
      return command_to_str[i].name;
    }
  }

  return NULL;
}

status_t parse_line_to_change(string_t *line, change_t *out) {
  status_t ret = SUCCESS;

  string_list_t list = {};
  ret = str_split(line, '\t', &list);
  if (ret != SUCCESS) {
    return ret;
  }

  if (list.len != 4) {
    return INVALID_ARGUMENT;
  }

  out->type = atoi(list.strings[0]->str);
  out->filename = list.strings[1]->str;
  out->line_no_affected = atol(list.strings[2]->str);
  out->post_line_no = atol(list.strings[3]->str);

  return ret;
}

status_t parse_file_to_changes(const char *filename, changes_t *out) {
  string_list_t line_buffer = {};
  status_t ret = read_file_to_line_buffer(filename, &line_buffer);
  if (ret != SUCCESS) {
    if (ret == NULL_PTR) {
      ret = create_command((char *)filename);

      if (ret != SUCCESS) {
        err_log("Could not create %s file. Why: `%d`. %s\n", filename, ret,
                strerror(errno));

        errno = 0;

        return ret;
      }

      return parse_file_to_changes(filename, out);
    }

    return ret;
  }

  for (size_t i = 0; i < line_buffer.len; i++) {
    change_t change = {};
    ret = parse_line_to_change(line_buffer.strings[i], &change);
    if (ret != SUCCESS) {
      continue;
    }

    out->changes = realloc(out->changes, (out->len + 1) * sizeof(change_t));
    if (out->changes == NULL) {
      return MEMORY_ALLOCATION_FAILED;
    }

    out->changes[out->len] = change;
    out->len++;
  }

  str_list_dealloc(&line_buffer);

  return SUCCESS;
}

status_t write_change_to_file(const char *filename, change_t change) {
  string_t *line = str_fmt("%d\t%s\t%ld\t%ld\n", change.type, change.filename,
                           change.line_no_affected, change.post_line_no);

  if (line == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  FILE *file = fopen(filename, "a");
  if (file == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for writes (appends) at `%s`. Why: `%s`",
            filename, error);

    return FILE_WRITE_FAILED;
  }

  int written = fputs(line->str, file);
  if (written < 0) {
    err_log("Could not write to file at `%s`. Why: `%s`", filename,
            strerror(errno));

    return FILE_WRITE_FAILED;
  }

  file_close(filename, file);
  str_dealloc(line);

  return SUCCESS;
}