#include <stdint.h>

#ifndef _EDITOR_STRING_H
#define _EDITOR_STRING_H

/* A dynamically-allocated string type. Not optimised but works well for small
 * to medium strings. I hope to store file contents in ropes and just use these
 * strings inside of these.*/
typedef struct string {
  /* The underlying character buffer for the string. */
  char *str;
  /* The actual length of the string, excluding the null terminator. */
  uint64_t len;
  /* The capacity allocated for the string, must be sufficient before passing
   * the char* `str` buffer to functions like sprintf. */
  uint64_t capacity;
} string_t;

/*
 * Creates a new empty `string_t`. Caller is responsible for deallocating the
 * `string_t` by calling `str_dealloc`.
 *
 * Returns `NULL` if we failed to allocate enough space for the string struct.
 */
string_t *str_new();

/*
 * Creates a new `string_t` with initial contents from `original`. Caller is
 * responsible for deallocating the `string_t` by calling `str_dealloc`.
 *
 * Returns `NULL` if we failed to allocate enough space for the string struct or
 * the copy of the original string.
 */
string_t *str_new_from_str(const char *original);

/*
 * To allocate space for a string of capacity `capacity`. Caller is responsible
 * for deallocating the `string_t` by calling `str_dealloc`.
 *
 * Returns `NULL` if we failed to allocate enough space for the string `struct`
 * or the char* `str`.
 */
string_t *str_new_with_capacity(uint64_t capacity);

/*
 * Appends a string `appended` to the end of the string.
 *
 * Returns -1 if an error occurred, else the new length of the string.
 *
 * Prefer to use `str_fmt` from `<util/fmt.h>` for string formatting operations,
 * unless you are printing to the terminal, then just use printf as normal.
 */
int str_append(string_t *str, const char *appended);

/*
 * Deallocates the string to free up some heap memory. Frees the allocated
 * structure as well as the `char*` buffer inside of it, setting `str`'s pointer
 * to NULL.
 *
 * To avoid use after free bugs, check your `string_t` is valid i.e. not NULL.
 */
void str_dealloc(string_t *str);

#endif