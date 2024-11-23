#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <util/fmt.h>

string_t *str_fmt(const char *fmt, ...) {
  va_list ap;
  int output_len = 0;

  va_start(ap, fmt);
  output_len = vsnprintf(NULL, 0, fmt, ap);
  va_end(ap);

  if (output_len == -1)
    return NULL;

  string_t *str = (string_t *)malloc(sizeof(string_t));
  if (str == NULL)
    return NULL;

  int ret = str_new_with_len(str, output_len);
  if (ret != 0) {
    str_dealloc_heap(str);
    return NULL;
  }

  va_start(ap, fmt);
  ret = vsnprintf(str->str, output_len + 1, fmt, ap);
  va_end(ap);

  str->len = output_len;
  str->capacity = output_len + 1;

  if (ret < 0) {
    str_dealloc_heap(str);
    return NULL;
  }

  return str;
}