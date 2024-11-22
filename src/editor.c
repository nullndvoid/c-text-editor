#include <stdio.h>
#include <string.h>

#include <editor/fs.h>
#include <editor/string.h>
#include <util/fmt.h>

int main(void) {
  string_t *str = str_new_from_str("Hello, world!");

  printf("%lu, %s\n", str->len, str->str);

  str_append(str, " Also hello to C.");

  printf("%lu, %s\n", strlen(str->str), str->str);

  /* Formatted message support, which may be useful for when I do not want to
   * immediately output strings etc. Simple append operations should prefer to
   * use str_append. */
  string_t *s = str_fmt("This is a test string... %d %s\n", 9, str->str);
  puts(s->str);

  str_dealloc(s);
  str_dealloc(str);

  string_t *fc = read_file_to_eof("./build/build.ninja");
  if (fc == NULL) {
    puts("Something went wrong");
  }

  puts(fc->str);

  return 0;
}
