#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/string.h>
#include <sys/types.h>

int str_free_space(string_t *str) { return (str->capacity - str->len); }

string_t *str_new() {
  // Allocate enough room for a string_t.
  void *s_ptr = malloc(sizeof(string_t));
  if (s_ptr == NULL) {
    perror("Error allocating space for your string_t... :(\n");
    return NULL;
  }

  string_t s = {.len = 0, .str = NULL, .capacity = 0};
  s_ptr = memcpy(s_ptr, &s, sizeof(string_t));

  return (string_t *)s_ptr;
}

/* We copied the original string to ensure that the original string is not
 * mutated if I were to say `str->str[0] = '\0'` for example.*/
string_t *str_new_from_str(const char *original) {
  string_t *str = str_new();
  if (str == NULL)
    return NULL;

  size_t len = strlen(original);
  void *buf = calloc(len + 1, sizeof(char));

  if (buf == NULL)
    return NULL;

  str->str = (char *)buf;

  strncpy(str->str, original, len);

  str->len = len;
  str->capacity = len + 1;

  return str;
}

int str_append(string_t *str, const char *appended) {
  return str_append_n(str, appended, strlen(appended));
}

void str_clear(string_t *str) {
  free(str->str);
  str->len = 0;
  str->capacity = 0;
  str->str = NULL;
}

int str_append_n(string_t *str, const char *appended, int len) {
  if (str == NULL)
    return -1;

  if (str->str == NULL) {
    string_t *str = str_new_from_str(appended);

    if (str == NULL)
      return -1;

    return str->len;
  }

  size_t appended_str_len = len;
  size_t free_space = str_free_space(str);

  if (free_space > appended_str_len) {
    /* Overwrite str->str[len], which is the null terminator. We have sufficient
     * free space. */
    strncpy(str->str + str->len, appended, free_space - 1);

    str->len = appended_str_len + str->len;
    /* Just in case someone corrupts the C string before calling this function.
     * (We cannot guarantee trailing spaces in the array are '\0').
     */
    str->str[str->len] = '\0';

    return str->len;
  }

  /* Otherwise we allocate enough space to copy the appended string and we can
   * overwrite the null terminator. */
  size_t to_allocate = appended_str_len - free_space;

  // Automatically updates the str capacity.
  int new_capacity = str_extend(str, to_allocate);
  if (new_capacity == -1)
    return -1;

  strcpy(str->str + str->len, appended);
  str->len = appended_str_len + str->len;

  return str->len;
}

string_t *str_new_with_capacity(uint64_t capacity) {
  string_t *str = str_new();
  if (str == NULL)
    return NULL;

  void *str_buf = calloc(capacity, sizeof(char));
  if (str_buf == NULL) {
    perror("Error: could not allocate enough space for the string.");
    return NULL;
  }

  str->str = (char *)str_buf;
  str->len = 0;
  str->capacity = capacity;

  return str;
}

int str_extend(string_t *str, uint64_t extend) {
  if (str == NULL) {
    return -1;
  }

  if (str->str == NULL) {
    string_t *str = str_new_with_capacity(extend);

    if (str == NULL)
      return -1;

    return str->capacity;
  }

  void *buf = reallocarray(str->str, extend + str->capacity, sizeof(char));
  if (buf == NULL) {
    perror("Error: could not extend the string.");
    return -1;
  }

  str->str = (char *)buf;
  str->capacity = extend + str->capacity;

  return str->capacity;
}

void str_dealloc(string_t *str) {
  if (str->str != NULL)
    free(str->str);

  free(str);

  return;
}