#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include <editor/fs.h>
#include <editor/piece_table.h>
#include <editor/string.h>
#include <util/fmt.h>

int main(int argc, char **argv) {
  if (argc == 1) {
    puts("Please provide a file to open!");
    exit(1);
  }

  string_t *contents = read_file_to_eof(argv[1]);
  if (contents == NULL)
    exit(1);

  pt_status_t pt_status;
  pt_buffers_t bufs = {};

  pt_status = ptb_init(&bufs, contents);
  if (pt_status != SUCCESS)
    exit(1);

  puts(contents->str);
  str_dealloc_heap(contents);

  pt_status = ptb_deinit(&bufs);
  if (pt_status != SUCCESS)
    exit(1);

  return 0;
}
