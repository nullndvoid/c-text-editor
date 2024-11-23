#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/fs.h>
#include <editor/string.h>
#include <util/fmt.h>

int main(void) {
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
  str_dealloc(s);

  char path_buf[PATH_MAX];

  printf("Enter a path to a file: ");

  char *path = fgets(path_buf, PATH_MAX, stdin);
  for (unsigned int i = 0; i < sizeof(path_buf); i++) {
    if (path[i] != '\n') {
      continue;
    }

    path[i] = '\0';
    break;
  }

  const string_t *contents = read_file_to_eof(path);
  if (contents == NULL)
    exit(1);

  puts(contents->str);

  return 0;
}
