#include <stdlib.h>
#include <string.h>
#include <util/vec.h>

vec_status_t vec_new(vec_t *vec, size_t type_size, size_t initial_capacity) {
  /* Create and memcpy the default struct for the vector. */
  vec_t new_vec = {NULL, type_size, 0, initial_capacity};
  *vec = new_vec;

  void *buf = calloc(initial_capacity, type_size);
  if (buf == NULL)
    return MEMORY_ALLOCATION_FAILED;

  vec->data = buf;

  return SUCCESS;
}

void vec_dealloc(vec_t *vec) {
  if (vec == NULL)
    return;

  free(vec->data);
  vec->data = NULL;
}

void *vec_get(const vec_t *vec, size_t index) {
  if (vec == NULL || index >= vec->len || vec->data == NULL)
    return NULL;

  return (vec->data + index * vec->type_size);
}

vec_status_t vec_append(vec_t *vec, void *data, size_t type_size) {
  if (vec == NULL || data == NULL || type_size != vec->type_size ||
      vec->data == NULL)
    return NULL_VEC_OR_DATA_PTR;

  /* About to run out of space, reallocate. */
  if (vec->len + 1 == vec->capacity) {
    vec->capacity *= 2;
    vec->data = reallocarray(vec->data, vec->capacity, vec->type_size);
    if (vec->data == NULL) {
      vec->capacity /= 2;
      return MEMORY_ALLOCATION_FAILED;
    }
  }

  void *tail;

  if (vec->len == 0)
    tail = vec->data;
  else
    tail = vec->data + vec->len * vec->type_size;

  memcpy(tail, data, type_size);
  vec->len += 1;

  return SUCCESS;
}