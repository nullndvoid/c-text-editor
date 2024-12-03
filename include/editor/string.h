#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <util/error.h>

#ifndef _EDITOR_STRING_H
#define _EDITOR_STRING_H

#define STRING_T_ALIGNMENT 32

/* A dynamically-allocated string type. Not optimised but works well for small
 * to medium strings. Downside is that the elements are contiguous so
 * edit operations can have a worst case time complexity of O(n), although we
 * store the file contents in a list of lines so that is less of a problem. */
typedef struct string {
  /* The underlying character buffer for the string. */
  char *str;
  /* The actual length of the string, excluding the null terminator. */
  uint64_t len;
  /* The capacity allocated for the string, must be sufficient before passing
   * the char* `str` buffer to functions like sprintf. */
  uint64_t capacity;
  /* Set if the structure was heap allocated. */
  bool heap_allocated;
} string_t;

typedef struct string_list {
  string_t **strings;
  /* The number of strings in the list. */
  size_t len;
} string_list_t;

/* TODO: Switch to status_t for error codes. */

/*
 * Creates a new empty `string_t`. Returns 0 if no error ocurred, otherwise -1.
 * Errors should only be returned if the pointer was invalid.
 */
int str_new(string_t *str);

/*
 * Creates a new `string_t` with initial contents from `original`.
 * Returns 0 if no error ocurred, otherwise -1.
 */
int str_new_from_str(string_t *str, const char *original);

/*
 * To allocate space for a string of length 'len', excluding the NULL
 * terminator. Returns 0 if no error ocurred, otherwise -1.
 */
int str_new_with_len(string_t *str, uint64_t len);

/*
 * Appends a string `appended` to the end of the string. This MUST be
 * null-terminated.
 *
 * Returns a status code. If an error occurred, this is not `SUCCESS`.
 *
 * Prefer to use `str_fmt` from `<util/fmt.h>` for string formatting operations,
 * unless you are printing to the terminal, then just use printf as normal.
 */
status_t str_append(string_t *str, const char *appended);

/* Appends a character to the string. Returns -1 if an error occurred. */
status_t str_append_char(string_t *str, char to_insert);

/*
 * Deallocates the string to free up some heap memory. Frees the allocated
 * char buffer, setting the internal `str` pointer to NULL.
 *
 * If the structure was heap allocated this will also free it.
 */
void *str_dealloc(string_t *str);

/*
 * Pre allocates an extra `extend` number of bytes. Returns 0 on errors,
 * otherwise the new capacity is returned.
 */
uint64_t str_extend(string_t *str, uint64_t extend);

/* Clears the string, resetting the length but not freeing previously allocated
 * memory. */
void str_clear(string_t *str);

/* Returns a substring of the original string between start and end (which are
 * 0-based indexes). Returns NULL on errors. */
string_t *str_substr(const string_t *str, uint64_t start, uint64_t end);

status_t str_split(const string_t *str, char delimiter, string_list_t *out);

/* Frees items in a `string_list_t`. Caller is responsible for avoiding
 * subsequent uses after free. */
status_t str_list_dealloc(string_list_t *list);

status_t str_list_insert(string_list_t *list, size_t idx, string_t *str);

status_t str_list_replace(string_list_t *list, size_t idx, string_t *str);

status_t str_list_append(string_list_t *out, string_t *str);

#endif