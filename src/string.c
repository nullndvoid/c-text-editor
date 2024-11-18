#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <editor/string.h>

string_t *str_new() {
  // Allocate enough room for a string_t.
  void *s_ptr = malloc(sizeof(string_t));
  if (s_ptr == NULL) {
    // printf("");
    perror("Error allocating space for your string_t... :(\n");
  }

  string_t s = {.len = sizeof(char) * 8, .str = NULL};
  s_ptr = memcpy(s_ptr, &s, sizeof(string_t));

  return (string_t *)s_ptr;
}

string_t *str_new_from_str(const char *original) {
  string_t *str = str_new();
  if (str == NULL) {
    perror("bleh string was NULL");
  }

  size_t original_len = strlen(original);
  void *str_ptr = malloc(original_len);
  if (str_ptr == NULL) {
    perror("Could not allocate memory for your string... :(");
  }

  str->str = str_ptr;
  str->len = original_len;

  strcpy(str->str, original);

  return (string_t *)str;
}

void str_append(string_t *str, const char *appended) {
  if (str == NULL) {
    // Not my problem.
    fprintf(stderr, "error: string_t is null!\n");
    return;
  }

  size_t appended_len = strlen(appended);
  size_t capacity_increase = appended_len;

  void *tmp = realloc(str->str, capacity_increase + str->len);
  if (tmp == NULL) {
    perror("realloc failed :(");
  }

  strcpy(tmp + str->len, appended);

  str->str = tmp;
  str->len = appended_len + str->len;

  str->str[str->len] = '\0';
}

void str_dealloc(string_t *str) {
  free(str->str);
  free(str);

  str = NULL;

  return;
}