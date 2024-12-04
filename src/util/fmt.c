#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <util/fmt.h>

string_t *str_fmt(const char *fmt, ...) {
  va_list var_args;
  int output_len = 0;

  va_start(var_args, fmt);

  va_list dest;
  va_copy(dest, var_args);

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

  ret = vsnprintf(str->str, output_len + 1, fmt, dest);
  va_end(dest);

  str->len = output_len;
  str->capacity = output_len + 1;
  str->heap_allocated = true;

  if (ret < 0) {
    str_dealloc(str);
    return NULL;
  }

  return str;
}

void _trace_exit(const char *filename, int line_no, void clean_up(void),
                 const char *fmt, ...) {
  va_list var_args;

  va_start(var_args, fmt);
  fprintf(stderr, "trace_exit at (%s:%d) with error: ", filename, line_no);
  vfprintf(stderr, fmt, var_args);
  fprintf(stderr, "\n");
  va_end(var_args);

  clean_up();
  exit(1);
}

void _trace_log(const char *filename, int line_no, const char *fmt, ...) {
  va_list var_args;
  va_start(var_args, fmt);

  fprintf(stderr, "trace_log at (%s:%d): ", filename, line_no);
  vfprintf(stderr, fmt, var_args);
  fprintf(stderr, "\n");

  va_end(var_args);
}

void _log(const char *fmt, ...) {
  va_list var_args;
  va_start(var_args, fmt);

  vfprintf(stderr, fmt, var_args);
  fprintf(stderr, "\n");

  va_end(var_args);
}