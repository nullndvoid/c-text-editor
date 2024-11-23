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

  void *buf = malloc(sizeof(string_t));
  if (buf == NULL)
    return NULL;

  string_t str = {};

  int ret = str_new_with_len(&str, output_len);
  if (ret != 0)
    return NULL;

  memcpy(buf, &str, sizeof(string_t));

  /* The initialised version which was copied into `str` then `buf`. */
  string_t *s = (string_t *)buf;

  va_start(ap, fmt);
  ret = vsnprintf(s->str, output_len + 1, fmt, ap);
  va_end(ap);

  s->len = output_len;
  s->capacity = output_len + 1;

  if (ret < 0) {
    free(s->str);
    free(s);

    return NULL;
  }

  return s;
}