#ifndef _EDITOR_CHANGELOG_H
#define _EDITOR_CHANGELOG_H

#include <editor/commands.h>
#include <stdint.h>

/* A single change in the changelog. */
typedef struct {
  command_type_t type;
  const char *filename;
  /* If zero, the operation did not impact a line specifically. */
  uint64_t line_no_affected;
  uint64_t post_line_no;
} change_t;

typedef struct {
  change_t *changes;
  size_t len;
} changes_t;

status_t parse_line_to_change(string_t *line, change_t *out);
status_t write_change_to_file(const char *filename, change_t change);
status_t parse_file_to_changes(const char *filename, changes_t *out);
const char *get_command_str(command_type_t type);

#endif