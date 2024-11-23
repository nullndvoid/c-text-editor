#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include <editor/fs.h>
#include <editor/piece_table.h>
#include <editor/string.h>
#include <util/fmt.h>

int main(int argc, char **argv) {
  int ret;
  string_t str = {};
  ret = str_new_from_str(&str, "Hello, world!");
  if (ret != 0)
    exit(1);

  str_append(&str, " Also hello to C.");

  /* Formatted message support, which may be useful for when I do not want to
   * immediately output strings etc. Simple append operations should prefer to
   * use str_append. */
  string_t *s =
      str_fmt("This is a string of len %d: \"%s\"\n", str.len, str.str);
  puts(s->str);

  str_dealloc(&str);
  str_dealloc_heap(s);

  if (argc == 1) {
    puts("Please provide a file to open!");
    exit(1);
  }

  string_t *contents = read_file_to_eof(argv[1]);
  if (contents == NULL)
    exit(1);

  string_t realpath_str = {};
  ret = str_new_with_len(&realpath_str, PATH_MAX);
  if (ret != 0)
    exit(1);

  char *path = realpath(argv[1], realpath_str.str);

  s = str_fmt("Read file at `%s`. Size was %dMB", path,
              contents->len / (1024 * 1024));
  str_dealloc(&realpath_str);

  puts(s->str);
  str_dealloc_heap(s);

  pt_status_t pt_status;
  pt_buffers_t bufs = {};

  pt_status = ptb_init(&bufs, contents);
  if (pt_status != SUCCESS)
    exit(1);

  str_dealloc_heap(contents);

  pt_status = ptb_deinit(&bufs);
  if (pt_status != SUCCESS)
    exit(1);

  return 0;
}
