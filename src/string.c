#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#include <editor/string.h>
#include <util/fmt.h>

uint64_t str_free_space(const string_t *str) {
  return (str->capacity - str->len);
}

int str_new(string_t *str) {
  if (str == NULL)
    return -1;

  string_t tmp = {.len = 0, .str = NULL, .capacity = 0};
  *str = tmp;

  return 0;
}

int str_new_with_len(string_t *str, uint64_t len) {
  if (str_new(str) != 0)
    return -1;

  void *buf = calloc(len + 1, sizeof(char));

  str->len = len;
  str->capacity = len + 1;

  if (buf == NULL) {
    char *err = strerror(errno);
    const string_t *out = str_fmt(
        "Error: Failed to allocate space for string with length %ld. Why: %s\n",
        err);

    if (out == NULL) {
      perror("Error: Failed to allocate space for string. Why: ");
      return -1;
    }

    puts(out->str);
    str_dealloc(str);
    return -1;
  }

  str->str = (char *)buf;

  return 0;
}

int str_new_from_str(string_t *str, const char *original) {
  uint64_t str_len = strlen(original);
  int new_len = str_new_with_len(str, str_len);

  if (new_len != 0)
    return -1;

  strncpy(str->str, original, str_len);
  str->str[str->len] = '\0';

  return 0;
}

void *str_dealloc(string_t *str) {
  if (str == NULL)
    return NULL;

  free(str->str);
  str->str = NULL;

  return NULL;
}

void *str_dealloc_heap(string_t *str) {
  if (str == NULL)
    return NULL;

  str_dealloc(str);
  free(str);

  return NULL;
}

uint64_t str_append(string_t *str, const char *appended) {
  if (str == NULL)
    return -1;

  uint64_t appended_len = strlen(appended);
  uint64_t free_space = str_free_space(str);
  uint64_t to_allocate = (free_space > appended_len) ? 0 : appended_len + 1;

  if (str->str == NULL) {
    if (str_new_from_str(str, appended) != 0) {
      return -1;
    }

    return str->len;
  }

  if (to_allocate == 0) {
    // Overwrite the null terminator of the original string. Remember len =
    // capacity - 1 which happens to be the last index of the old string.
    strncpy(&str->str[str->len], appended, appended_len);

    str->str[str->len] = '\0';
    str->len += appended_len;
  }

  if (str_extend(str, appended_len) == 0) {
    return -1;
  }

  strncpy(&str->str[str->len], appended, appended_len);
  str->len += appended_len;
  str->str[str->len] = '\0';

  return str->len;
}

uint64_t str_extend(string_t *str, uint64_t extend) {
  if (extend == 0)
    return 0;

  if (str == NULL)
    return 0;

  if (str->str == NULL) {
    if (str_new_with_len(str, extend - 1) != 0) {
      return 0;
    }

    return str->capacity;
  }

  void *buf = reallocarray(str->str, str->capacity + extend, sizeof(char));
  if (buf == NULL)
    return -1;

  str->str = (char *)buf;
  str->capacity += extend;

  return str->capacity;
}