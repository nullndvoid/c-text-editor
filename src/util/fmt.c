#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <util/fmt.h>

string_t *str_fmt(const char *fmt, ...) {
  va_list var_args;
  int output_len = 0;

  va_start(var_args, fmt);
  output_len = vsnprintf(NULL, 0, fmt, var_args);
  va_end(var_args);

  if (output_len == -1) {
    return NULL;
  }

  string_t *str = (string_t *)malloc(sizeof(string_t));
  if (str == NULL) {
    return NULL;
  }

  int ret = str_new_with_len(str, output_len);
  if (ret != 0) {
    str_dealloc(str);
    return NULL;
  }

  va_start(var_args, fmt);
  ret = vsnprintf(str->str, output_len + 1, fmt, var_args);
  va_end(var_args);

  str->len = output_len;
  str->capacity = output_len + 1;
  str->heap_allocated = true;

  if (ret < 0) {
    str_dealloc(str);
    return NULL;
  }

  return str;
}