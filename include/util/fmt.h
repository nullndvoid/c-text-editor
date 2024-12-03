#ifndef _UTIL_FMT_H
#define _UTIL_FMT_H

#include <editor/string.h>

/* Formatted string support, similar to using snprintf or sprintf but this is
 * safe and also stores extra metadata (length) as a bonus.
 *
 * Callers must make sure to free the returned string by calling `str_dealloc`
 * on it.
 */
string_t *str_fmt(const char *fmt, ...);

/* Prints a formatted error to stderr and a message alongside some source code
 * location information (filename, line number) and exits by returning NULL.
 *
 * Also calls the clean_up function.
 *
 * Call this with the macro `trace_exit`.
 */
void _trace_exit(const char *filename, int line_no, void clean_up(void),
                 const char *fmt, ...) __attribute__((noreturn));

#define trace_exit(fn, fmt, ...)                                               \
  _trace_exit(__FILE__, __LINE__, fn, fmt, __VA_ARGS__)

#endif