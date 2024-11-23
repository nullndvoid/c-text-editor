#include <editor/string.h>
#include <util/fmt.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* 4 KB block size as standard for IO operations. I will use the maximum of
 * this and whatever the filesystem recommends upon calling fstat. */
#define IO_BUFSIZE 4096

/* Gets the recommended block size for IO (in bytes) from the filesystem or
 * return a default. */
long get_block_size(const struct stat *s) {
  if (s == NULL)
    return IO_BUFSIZE;

  blksize_t block_size = s->st_blksize;
  return block_size;
}

/* Called when fread returns less bytes read than expected. */
void fread_error_handler(const char *filename, FILE *fp) {
  if (feof(fp) != 1) {
    return;
  }

  // TODO: This should probably not immediately exit in the future.
  if (ferror(fp) != 0) {
    char *error = strerror(errno);

    string_t const *output =
        str_fmt("Error reading first chunk from file at `%s`. Why: %s.\n",
                filename, error);

    if (output != NULL)
      puts(output->str);

    exit(1);
  }
}

string_t *read_file_to_eof(const char *filename) {
  struct stat s = {};
  int res = 0;

  FILE *fp = fopen(filename, "r");
  if (fp == NULL) {
    char *error = strerror(errno);
    string_t const *output =
        str_fmt("Error opening file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL)
      puts(output->str);

    exit(1);
  }

  res = fstat(fileno(fp), &s);
  if (res == -1) {
    perror("error getting file info.");
  }

  /* File size in bytes / block size = nblocks. Last block won't likely be full.
   */
  long block_size = get_block_size(&s);
  long file_size = s.st_size;
  int n_blocks = (int)(file_size / block_size);
  int remainder = ((file_size % block_size) == 0) ? 0 : 1;

  for (int i = 1; i <= n_blocks; i++) {
  }

  if (fclose(fp) != 0) {
    char *error = strerror(errno);
    string_t const *output =
        str_fmt("Error opening file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL)
      puts(output->str);

    exit(1);
  }

  return NULL;
}