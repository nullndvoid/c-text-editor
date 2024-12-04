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

/*
 * Prints a formatted error to stderr and a message alongside some source code
 * location information (filename, line number).
 *
 * Call this with the macro `trace_log`.
 */
void _trace_log(const char *filename, int line_no, const char *fmt, ...);

/*
#define trace_exit(fn, fmt, ...) \ _trace_exit(__FILE__, __LINE__, fn, fmt,
__VA_ARGS__)

#define trace_log(fmt, ...) _trace_log(__FILE__, __LINE__, fmt,
__VA_ARGS__)
*/

/*
 * Prints a formatted error to stderr. Call this with the macro `err_log`. If
 * DEBUG_PRINT is defined, then the source file and line number information is
 * also emitted.
 */
void _log(const char *fmt, ...);

#ifdef DEBUG_PRINT
#define err_log(fmt, ...) _trace_log(__FILE__, __LINE__, fmt, __VA_ARGS__)
#else
#define err_log(fmt, ...) _log(fmt, __VA_ARGS__)
#endif

#endif