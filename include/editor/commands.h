#ifndef _EDITOR_COMMANDS_H
#define _EDITOR_COMMANDS_H

#include <editor/string.h>
#include <stdint.h>
#include <util/error.h>

/* Types of commands the program accepts on the command line. */
typedef enum command_types {
  CREATE,
  COPY,
  DELETE,
  SHOW,
  APPEND_LINE,
  DELETE_LINE,
  SHOW_LINE,
  INSERT_LINE,
  HELP,
  ERROR,
  CHANGELOG,
} command_type_t;

/* Arguments passed to commands which expect a line number and filepath. */
typedef struct {
  char *filename;
  uint64_t lineno;
} line_op_t;

/* Arguments passed to the copy command. */
typedef struct {
  char *src;
  char *dest;
} copy_op_t;

/* Caution we are using an untagged union here. This is fine so long as we check
 * the type of the command being run. This is done in editor.c for now, which is
 * the one place accessing various fields of this union. */
typedef union command_args {
  /* Passed to commands which expect just one filepath. */
  char *file_op;
  /* Arguments passed to commands which expect a line number and filepath. */
  line_op_t line_op;
  /* Arguments passed to the copy command. */
  copy_op_t copy_op;
  /* This WILL be null, used for commands with no extra arguments. */
  void *null_op;
} command_args_t;

/* Command-line commands for the program are a pair of type and arguments. */
typedef struct command {
  /* The arguments to the command. Beware this is an untagged union and not
   * intended to be accessed directly, however the command dispatcher in
   * editor.c does do this. */
  command_args_t args;
  /* The type of command. */
  command_type_t type;
} command_t;

/* Creates a file at the inputted path if it does not already exist. If an error
 * occurs, the status code is not equal to SUCCESS. */
status_t create_command(char *filename);

/* Copies a file from `src` to `dest` as given on the command line. If an error
 * occurs, the status code is not equal to SUCCESS. */
status_t copy_command(copy_op_t copy_op);

/* Deletes a file at the inputted path if it exists. If an error occurs, the
 * returned status code is not equal to SUCCESS. */
status_t delete_command(char *filename);

/* Shows the contents of a file at the inputted path. If an error occurs, the
 * returned status code is not equal to SUCCESS. */
status_t show_command(char *filename);

/* Dispatches line-based commands separately to avoid cluttering editor.c with
 * many switch cases. These all require line numbers to be specified. If an
 * error occurs, the returned status code is not equal to SUCCESS. */
status_t line_command(command_t cmd);

/* Prints a description of all commands. */
void help_command();

/* Prints the changelog. */
void changelog_command();

/* Gets a command struct with the correct type and arguments. If an error
 * occurred during parsing, the type shall be ERROR. */
command_t get_command(int argc, char **argv);

#endif