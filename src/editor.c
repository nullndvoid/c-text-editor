#include <editor/string.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  string_t *str = str_new_from_str("Hello, world!");

  printf("%lu, %s\n", str->len, str->str);

  str_append(str, " Also hello to C.");

  printf("%lu, %s\n", strlen(str->str), str->str);

  // This is good practice and I can confirm in GDB whether this is deallocated
  // as expected.
  str_dealloc(str);

  return 0;
}
