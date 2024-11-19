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

#endif