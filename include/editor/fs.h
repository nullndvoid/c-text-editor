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

/* Copies a file.*/
status_t copy_file(const char *filename, const char *destination);

#endif