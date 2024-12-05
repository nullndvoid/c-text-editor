#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/editor.h>
#include <editor/string.h>
#include <util/error.h>
#include <util/fmt.h>

uint64_t str_free_space(const string_t *str) {
  return (str->capacity - str->len);
}

status_t str_new(string_t *str) {
  if (str == NULL) {
    return NULL_PTR;
  }

  string_t tmp = {.len = 0, .str = NULL, .capacity = 0};
  *str = tmp;

  return SUCCESS;
}

status_t str_new_with_len(string_t *str, uint64_t len) {
  status_t ret = str_new(str);
  if (ret != SUCCESS) {
    return ret;
  }

  void *buf = calloc(len + 1, sizeof(char));

  str->len = len;
  str->capacity = len + 1;

  if (buf == NULL) {
    char *err = strerror(errno);

    err_log(
        "Error: Failed to allocate space for string with length %ld. Why: %s\n",
        err);

    return MEMORY_ALLOCATION_FAILED;
  }

  str->str = (char *)buf;

  return SUCCESS;
}

status_t str_new_from_str(string_t *str, const char *original) {
  uint64_t str_len = strlen(original);
  status_t ret = str_new_with_len(str, str_len);

  if (ret != SUCCESS) {
    return ret;
  }

  strncpy(str->str, original, str_len);
  str->str[str->len] = '\0';

  return 0;
}

void *str_dealloc(string_t *str) {
  if (str == NULL) {
    return NULL;
  }

  if (str->str != NULL) {
    free(str->str);
    str->str = NULL;
  }

  if (str->heap_allocated) {
    free(str);
  }

  return NULL;
}

status_t str_append(string_t *str, const char *appended) {
  if (str == NULL) {
    return NULL_PTR;
  }

  uint64_t appended_len = strlen(appended);
  uint64_t free_space = str_free_space(str);
  uint64_t to_allocate = (free_space > appended_len) ? 0 : appended_len + 1;

  if (str->str == NULL) {
    status_t ret = str_new_from_str(str, appended);
    if (ret != SUCCESS) {
      return ret;
    }

    return SUCCESS;
  }

  if (to_allocate == 0) {
    // Overwrite the null terminator of the original string. Remember len =
    // capacity - 1 which happens to be the last index of the old string.
    strncpy(&str->str[str->len], appended, appended_len);

    str->len += appended_len;
    str->str[str->len] = '\0';
  }

  if (str_extend(str, appended_len) == 0) {
    return MEMORY_ALLOCATION_FAILED;
  }

  strncpy(&str->str[str->len], appended, appended_len);
  str->len += appended_len;
  str->str[str->len] = '\0';

  return SUCCESS;
}

uint64_t str_extend(string_t *str, uint64_t extend) {
  if (extend == 0) {
    return 0;
  }

  if (str == NULL) {
    return 0;
  }

  if (str->str == NULL) {
    status_t ret = str_new_with_len(str, extend - 1);
    if (ret != SUCCESS) {
      return ret;
    }

    return str->capacity;
  }

  void *buf = reallocarray(str->str, str->capacity + extend, sizeof(char));
  if (buf == NULL) {
    return -1;
  }

  str->str = (char *)buf;
  str->capacity += extend;

  return str->capacity;
}

string_t *str_substr(const string_t *str, uint64_t start, uint64_t end) {
  if (str == NULL || str->str == NULL || start > end || end > str->len) {
    return NULL;
  }

  string_t *substr = (string_t *)malloc(sizeof(string_t));

  if (substr == NULL) {
    return NULL;
  }

  size_t len = (start == end) ? 1 : end - start;

  if (str_new_with_len(substr, len) != SUCCESS) {
    str_dealloc(substr);

    return NULL;
  }

  strncpy(substr->str, &str->str[start], len);
  substr->str[substr->len] = '\0';
  substr->capacity = len + 1;
  substr->len = len;
  substr->heap_allocated = true;

  return substr;
}

status_t str_list_append(string_list_t *list, string_t *str) {
  if (str == NULL || str->str == NULL || list == NULL) {
    return NULL_PTR;
  }

  if (list->strings == NULL) {
    list->strings = (string_t **)malloc(sizeof(string_t *));
    if (list->strings == NULL) {
      return MEMORY_ALLOCATION_FAILED;
    }
  }

  if (list->len > 0) {
    string_t **new_string_list = (string_t **)reallocarray(
        list->strings, list->len + 1, sizeof(string_t *));

    if (new_string_list == NULL) {
      return MEMORY_ALLOCATION_FAILED;
    }

    list->strings = new_string_list;
  }

  list->strings[list->len] = str;
  list->len++;

  return SUCCESS;
}

status_t str_list_dealloc(string_list_t *list) {
  for (size_t i = list->len - 1; i > 0; i--) {
    if (list->strings[i] == NULL) {
      continue;
    }

    str_dealloc(list->strings[i]);
  }

  str_dealloc(list->strings[0]);
  free(list->strings);

  return SUCCESS;
}

/* Appends a blank line to the vector for use in `str_split`, which I have
 * refactored to reduce the complexity of the function. Returns errors if they
 * occur. */
status_t str_split_append_blank(string_list_t *out) {
  if (out == NULL) {
    return NULL_PTR;
  }

  /* I wanted to be 'correct' but this is valid for creating a blank string. */
  string_t *blank = str_fmt("");

  if (blank == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  if (str_list_append(out, blank) != SUCCESS) {
    str_dealloc(blank);

    return MEMORY_ALLOCATION_FAILED;
  }

  return SUCCESS;
}

/* Appends the last substring to the vector. Returns errors if they occur. For
 * use in `str_split`, which I have refactored to reduce the complexity of the
 * function. */
status_t str_split_append_last_substring(const string_t *str,
                                         size_t current_start,
                                         string_list_t *out) {
  if (str == NULL || str->str == NULL || out == NULL) {
    return NULL_PTR;
  }

  string_t *substr = str_substr(str, current_start, str->len);
  if (substr == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  if (str_list_append(out, substr) != SUCCESS) {
    str_dealloc(substr);

    return MEMORY_ALLOCATION_FAILED;
  }

  return SUCCESS;
}

/* Called on every iteration of `str_split` to ease readability. Returns errors
 * if they occur. */
status_t str_split_check_char(size_t *current_start, const string_t *str,
                              size_t idx, char delimiter, string_list_t *out) {
  if (str->str[idx] != delimiter) {
    return SUCCESS;
  }

  /* Repeated delimiters are added as blank spaces so we don't get empty lines
   * rendered as newlines if that makes sense. */
  if ((*current_start != 0) && (str->str[*current_start] == delimiter)) {
    if (str_split_append_blank(out) != SUCCESS) {
      return MEMORY_ALLOCATION_FAILED;
    }

    *current_start += 1;

    return SUCCESS;
  }

  string_t *substr = str_substr(str, *current_start, idx);

  if (substr == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  if (str_list_append(out, substr) != SUCCESS) {
    str_dealloc(substr);

    return MEMORY_ALLOCATION_FAILED;
  }

  *current_start = idx + 1;

  return SUCCESS;
}

status_t str_split(const string_t *str, char delimiter, string_list_t *out) {
  if (str == NULL || str->str == NULL || out == NULL) {
    return NULL_PTR;
  }

  size_t current_start = 0;
  for (size_t i = 0; i < str->len; i++) {
    status_t status =
        str_split_check_char(&current_start, str, i, delimiter, out);

    if (status != SUCCESS) {
      return status;
    }
  }

  /* Add a blank line if the last character was a delimiter e.g. \nEOF. */
  if (current_start == str->len) {
    return str_split_append_blank(out);
  }

  /* Otherwise, append the last substring. */
  return str_split_append_last_substring(str, current_start, out);
}

status_t str_append_char(string_t *str, char to_insert) {
  if (str == NULL) {
    return -1;
  }

  const char buf[] = {to_insert, '\0'};
  int ret = SUCCESS;
  if ((ret = str_append(str, buf)) != SUCCESS) {
    return ret;
  }

  return SUCCESS;
}

status_t str_list_insert(string_list_t *list, size_t idx, string_t *str) {
  if (list == NULL || str == NULL || list->strings == NULL) {
    return NULL_PTR;
  }

  if (idx > list->len) {
    return INVALID_ARGUMENT;
  }

  if (idx == list->len - 1) {
    return str_list_append(list, str);
  }

  string_t **str_list = (string_t **)reallocarray(
      list->strings, (list->len) + 1, sizeof(string_t *));

  if (str_list == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  for (size_t i = list->len; i > idx; i--) {
    str_list[i] = str_list[i - 1];
  }

  str_list[idx] = str;
  list->strings = str_list;
  list->len++;

  return SUCCESS;
}

status_t str_list_replace(string_list_t *list, size_t idx, string_t *str) {
  if (list == NULL || str == NULL || list->strings == NULL) {
    return NULL_PTR;
  }

  if (idx >= list->len) {
    return INVALID_ARGUMENT;
  }

  str_dealloc(list->strings[idx]);
  list->strings[idx] = str;

  return SUCCESS;
}

status_t str_list_delete(string_list_t *list, size_t idx) {
  if (list == NULL || list->strings == NULL) {
    return NULL_PTR;
  }

  if (idx >= list->len) {
    return INVALID_ARGUMENT;
  }

  str_dealloc(list->strings[idx]);
  for (size_t i = idx; i < list->len - 1; i++) {
    list->strings[i] = list->strings[i + 1];
  }

  list->strings[list->len - 1] = NULL;

  string_t **str_list = (string_t **)reallocarray(
      list->strings, (list->len) - 1, sizeof(string_t *));

  if (str_list == NULL) {
    return MEMORY_ALLOCATION_FAILED;
  }

  list->strings = str_list;
  list->len--;

  return SUCCESS;
}

status_t str_substr_or_less(const string_t *str, uint64_t start, uint64_t end,
                            string_t *out) {
  if (str == NULL || str->str == NULL || out == NULL) {
    return NULL_PTR;
  }

  if (start > end) {
    start = end;
  }

  if (end >= str->len) {
    end = str->len;
  }

  string_t *outp = str_substr(str, start, end);
  memcpy(out, outp, sizeof(string_t));

  return SUCCESS;
}

status_t str_chunks(const string_t *str, uint64_t chunk_size,
                    string_list_t *out) {
  if (str == NULL || str->str == NULL || out == NULL) {
    return NULL_PTR;
  }

  if (chunk_size == 0) {
    return INVALID_ARGUMENT;
  }

  size_t chunks = str->len / chunk_size;

  for (size_t i = 0; i <= chunks; i++) {
    string_t *chunk = malloc(sizeof(string_t));
    if (chunk == NULL) {
      return MEMORY_ALLOCATION_FAILED;
    }
    chunk->heap_allocated = true;

    status_t ret =
        str_substr_or_less(str, (i * chunk_size), (i + 1) * chunk_size, chunk);

    if (ret != SUCCESS) {
      return ret;
    }

    status_t status = str_list_append(out, chunk);

    if (status != SUCCESS) {
      str_dealloc(chunk);
      return status;
    }
  }

  return SUCCESS;
}
