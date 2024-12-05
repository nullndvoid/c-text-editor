#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/changelog.h>
#include <editor/commands.h>
#include <editor/editor.h>
#include <editor/fs.h>
#include <util/error.h>
#include <util/fmt.h>

int main(int argc, char **argv) {
  run_command_from_args(argc, argv);

  return 0;
}

void run_command_from_args(int argc, char **argv) {
  command_t cmd = get_command(argc, argv);

  switch (cmd.type) {
  case HELP:
    help_command();
    break;

  case CHANGELOG:
    changelog_command();
    break;
  case CREATE:
    create_command(cmd.args.file_op);
    break;
  case COPY:
    copy_command(cmd.args.copy_op);
    break;
  case DELETE:
    delete_command(cmd.args.file_op);
    break;
  case SHOW:
    show_command(cmd.args.file_op);
    break;
  case ERROR:
    puts("Error getting command! Run with `help` for a brief description of "
         "commands.");
    break;
  /* Line commands otherwise. */
  default:
    line_command(cmd);
    break;
  }

  /* Print a blank line to make the output easier to read. */
  puts("");
}
