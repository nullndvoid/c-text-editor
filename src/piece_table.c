#include <stddef.h>
#include <stdlib.h>

#include <editor/piece_table.h>
#include <string.h>

pt_status_t ptb_init(pt_buffers_t *bufs, const string_t *original) {
  if (bufs == NULL || original == NULL) {
    return NULL_BUFFER;
  }

  bufs->original = original;

  string_t a = {};
  void *append = malloc(sizeof(string_t));
  if (append == NULL)
    return MEMORY_ALLOCATION_FAILED;

  memcpy(append, &a, sizeof(string_t));

  string_t *append_str = (string_t *)append;
  str_new(append_str);

  bufs->append = append_str;

  return SUCCESS;
}

pt_status_t ptb_deinit(pt_buffers_t *bufs) {
  if (bufs == NULL)
    return SUCCESS;

  str_dealloc_heap(bufs->append);

  return SUCCESS;
}