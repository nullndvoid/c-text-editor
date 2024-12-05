#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <util/error.h>

#ifndef _EDITOR_STRING_H
#define _EDITOR_STRING_H

#define STRING_T_ALIGNMENT 32

/* A dynamically-allocated string type. */
typedef struct string {
  /* The underlying character buffer for the string. */
  char *str;
  /* The actual length of the string, excluding the null terminator. */
  uint64_t len;
  /* The capacity allocated for the string. Usually len + 1. */
  uint64_t capacity;
  /* Set if the structure was heap allocated, to free heap alloc'ed
   * `string_t` 's.
   */
  bool heap_allocated;
} string_t;

typedef struct string_list {
  string_t **strings;
  /* The number of strings in the list. */
  size_t len;
} string_list_t;

/*
 * Creates a new empty `string_t`. Returns 0 if no error ocurred, otherwise -1.
 * Errors should only be returned if the pointer was invalid.
 */
status_t str_new(string_t *str);

/*
 * Creates a new `string_t` with initial contents from `original`.
 * Returns 0 if no error ocurred, otherwise -1.
 */
status_t str_new_from_str(string_t *str, const char *original);

/*
 * To allocate space for a string of length 'len', excluding the NULL
 * terminator. Returns 0 if no error ocurred, otherwise -1.
 */
status_t str_new_with_len(string_t *str, uint64_t len);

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

/* Returns a substring of the original string between start and end (which are
 * 0-based indexes). Returns NULL on errors. */
string_t *str_substr(const string_t *str, uint64_t start, uint64_t end);

/* Splits a string into substrings based on a delimiter. Returns errors if they
 * occur. */
status_t str_split(const string_t *str, char delimiter, string_list_t *out);

/* Frees items in a `string_list_t`. Caller is responsible for avoiding
 * subsequent uses after free. */
status_t str_list_dealloc(string_list_t *list);

status_t str_list_insert(string_list_t *list, size_t idx, string_t *str);

status_t str_list_replace(string_list_t *list, size_t idx, string_t *str);

status_t str_list_append(string_list_t *list, string_t *str);

status_t str_list_merge(string_list_t *list, string_t *out);

status_t str_list_delete(string_list_t *list, size_t idx);

/* Splits a string into chunks of size `chunk_size`. */
status_t str_chunks(const string_t *str, uint64_t chunk_size,
                    string_list_t *out);

#endif