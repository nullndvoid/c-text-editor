#include <stdint.h>

#ifndef _EDITOR_STRING_H
#define _EDITOR_STRING_H

typedef struct string {
  char *str;
  uint64_t len;
} string_t;

/*
 * Creates a new empty `string_t`. Caller is responsible for deallocating the
 * `string_t` by calling `str_dealloc`.
 */
string_t *str_new();
string_t *str_new_from_str(const char *original);

/*
 * Appends a string `appended` to the end of the string.
 */
void str_append(string_t *str, const char *appended);

/*
 * Deallocates the string to free up some heap memory. Frees the allocated
 * structure as well as the `char*` buffer inside of it, setting `str`'s pointer
 * to NULL.
 *
 * To avoid use after free bugs, check your `string_t` is valid i.e. not NULL.
 */
void str_dealloc(string_t *str);

#endif