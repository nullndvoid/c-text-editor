#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <util/error.h>

#ifndef _EDITOR_STRING_H
#define _EDITOR_STRING_H

#define STRING_T_ALIGNMENT 32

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
  /* Set if the structure was heap allocated. */
  bool heap_allocated;
} string_t;

typedef struct string_list {
  string_t **strings;
  size_t len;
  /* Used to store the maximum length of the longest string in the list, used
   * for rendering the string to the screen etc. */
  size_t maxlen;
} string_list_t;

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
 * Returns -1 if an error occurred, else the new length of the string.
 *
 * Prefer to use `str_fmt` from `<util/fmt.h>` for string formatting operations,
 * unless you are printing to the terminal, then just use printf as normal.
 */
uint64_t str_append(string_t *str, const char *appended);

/*
 * A safe version of str_append for use with non null terminated user input,
 * such as when reading from a file. This should be used when strlen would
 * return an incorrect value.
 */
uint64_t str_append_n(string_t *str, const char *appended, uint64_t len);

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

/* Clears the string, resetting the length and capacity and freeing previously
 * allocated memory. This method is safe to use with `str_dealloc` because it
 * checks the pointers passed into it are not null. */
void str_clear(string_t *str);

/* Returns a substring of the original string between start and end (which are
 * 0-based indexes). Returns NULL on errors. */
string_t *str_substr(const string_t *str, uint64_t start, uint64_t end);

status_t str_split(const string_t *str, char delimiter, string_list_t *out);

/* Frees items in a `string_list_t`. Caller is responsible for avoiding
 * subsequent uses after free. */
status_t str_list_dealloc(string_list_t *list);

#endif