// Greatly inspired by the piece table used in Microsoft Word and many editors
// since it. The following data structures are written using the information
// provided by Avery Laird on her blog:
// https://www.averylaird.com/programming/the%20text%20editor/2017/09/30/the-piece-table.html
//
// This and other sources will be referenced in the Google Doc as required.
//
// Another helpful source was by Darren Burns, found here:
// https://dev.to/_darrenburns/the-piece-table---the-unsung-hero-of-your-text-editor-al8

#ifndef _EDITOR_PT_H
#define _EDITOR_PT_H

#include <editor/string.h>
#include <stdint.h>

typedef struct piece_table_buffers {
  /* The original contents of the file. */
  const string_t *original;
  /* Append-only/edit buffer. */
  string_t *append;
} pt_buffers_t;

/* Which file to select when creating entries for the piece table. */
typedef enum piece_table_file_type {
  ORIGINAL = 0,
  NEW = 1,
} pt_filetype_t;

typedef struct piece_table_row {
  pt_filetype_t file_type;
  uint64_t start_index;
  uint64_t length;
  /* Keeps track of line starts so we can render line numbers etc. We can
   * calculate these once and update as required. */
  uint64_t *line_starts;
} pt_row_t;

typedef struct piece_table {
  struct piece_table *next_entry;
  struct piece_table *prev_entry;
  pt_row_t *row;
} pt_t;

/* An enum of returned status codes for pt_, ptb_, ptr_ functions defined in
 * this header file. Beats returning -1 or NULL. */
typedef enum pt_errors {
  /* All went well :) */
  SUCCESS = 0,
  /* Happens on memory allocation failures, this is basically fatal as we are
   * probably OOM. */
  MEMORY_ALLOCATION_FAILED = 1,
  /* Happens when a string buffer is unexpectedly a NULL pointer. */
  NULL_BUFFER = 2
} error_t;

/* Initialises the original/read-only buffer and append buffer. Returns NULL on
 * errors. */
error_t ptb_init(pt_buffers_t *bufs, const string_t *original);

/* Frees the append only buffer but not the original buffer as the caller
 * retains ownership. */
error_t ptb_deinit(pt_buffers_t *bufs);

/* Appends to the 'append' file. Should be called when edits are made. */
void ptb_append(pt_buffers_t *ptb, const string_t *append);

/* Appends to the piece table. */
void pt_append();

void ptr_apply_edit(pt_row_t *row, pt_buffers_t *buf);

#endif