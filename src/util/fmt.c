#include <stdarg.h>
#include <stdio.h>
#include <util/fmt.h>

string_t *str_fmt(const char *fmt, ...) {
  va_list ap;
  int capacity = 0;

  va_start(ap, fmt);
  capacity = vsnprintf(NULL, 0, fmt, ap);
  va_end(ap);

  if (capacity == -1)
    return NULL;

  string_t *str = str_new_with_capacity(capacity + 1);

  if (str == NULL)
    return NULL;

  va_start(ap, fmt);
  int ret = vsnprintf(str->str, capacity + 1, fmt, ap);
  va_end(ap);

  str->len = capacity;
  str->capacity = capacity + 1;

  if (ret < 0) {
    return NULL;
  }

  return str;
}