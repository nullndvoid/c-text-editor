#ifndef _EDITOR_FS_H
#define _EDITOR_FS_H

#include <editor/string.h>

/* Returns NULL if the file cannot be read. Otherwise a `string_t` is returned
 * with the contents of the file. Caller is responsible for deallocating this
 * string with `str_dealloc`. */
string_t *read_file_to_eof(const char *filename);

/* Returns an error if the file cannot be read. Otherwise line_buffer is
 * populated with a list of lines in the file. Caller is responsible for
 * deallocating this with `str_list_dealloc`. */
status_t read_file_to_line_buffer(const char *filename,
                                  string_list_t *line_buffer);

/* Copies a file at `filename` to `destination`. If `src` does not exist or
 * `dest` already exists, returns an error. */
status_t copy_file(const char *src, const char *dest);

/* Creates a file at `filename`. If it already exists, returns an error. */
status_t create_file(const char *filename);

/* Deletes a file at `filename`. If it does not exist, returns an error. */
status_t delete_file(const char *filename);

/* Reads a line from a file at `filename` into `line`. This is intended for
 * stdin because it is otherwise inefficient. */
status_t read_line_from_file(const char *filename, string_t *line,
                             uint64_t line_no);

/* Saves the contents of a line buffer to its file at `dest`. Returns errors as
 * required, or SUCCESS otherwise. Normal behaviour is to append a newline to
 * every line but the last and also `skip_me`. Se `skip_me` to 0 to perform the
 * normal behaviour. */
status_t save_lines_to_file(string_list_t *lines, const char *dest,
                            uint64_t skip_me);

#include <stdio.h>
void file_close(const char *filename, FILE *stream);

#endif