#include <editor/string.h>
#include <stdio.h>

int main(int argc, char **argv) {
  const char *test_string = "Hello, world!";
  string_t *str = str_new_from_str(test_string);

  printf("%lu, %s\n", str->len, str->str);

  str_append(str, " Hello, mars.");

  printf("%lu, %s\n", str->len, str->str);

  return 0;
}
