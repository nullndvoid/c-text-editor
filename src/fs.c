#include <editor/string.h>
#include <util/fmt.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* 128 KB block size as standard for IO operations. I will use the maximum of
 * this and whatever the filesystem recommends upon calling fstat. */
#define IO_BUFSIZE 128 * 1024

string_t *read_file_to_eof(const char *filename) {
  string_t *buffer = str_new();
  struct stat *s = NULL;
  int res = 0;

  FILE *fp = fopen(filename, "r");
  if (fp == NULL) {
    char *error = strerror(errno);
    string_t *output =
        str_fmt("Error opening file at `%s`. Why: %s.\n", filename, error);

    puts(output->str);
    exit(1);
  }

  res = fstat(fp->_fileno, s);
  if (res == -1) {
    perror("error getting file info.");
  }

  // blksize_t block_size = s->st_blksize;
  // long file_size = s->st_size;

  return buffer;
}