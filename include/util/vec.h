// A simple dynamically allocated list.
#ifndef _UTIL_VEC_H_
#define _UTIL_VEC_H_

#include <stdio.h>

typedef struct vec {
  void *data;
  /* The size of the type to store. */
  size_t type_size;
  /* The length of the list. Typically capacity - 1 because we allocate space
   * for the NULL terminator. */
  size_t len;
  size_t capacity;
} vec_t;

typedef enum vec_errors {
  SUCCESS = 0,
  MEMORY_ALLOCATION_FAILED = 1,
  NULL_VEC_OR_DATA_PTR = 2
} vec_status_t;

#define VEC_APPEND(v, d) vec_append(v, (void *)d, sizeof(d));

vec_status_t vec_new(vec_t *vec, size_t type_size, size_t initial_capacity);

/* To avoid bugs, try to call VEC_APPEND, which ensures you pass in the correct
 * type_size. Appends a value to the end of the vector, returning SUCCESS / 0 if
 * no error occurred. */
vec_status_t vec_append(vec_t *vec, void *data, size_t type_size);
void vec_dealloc(vec_t *vec);
void *vec_get(const vec_t *vec, size_t index);

#endif