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
long get_block_size(struct stat *s) {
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

    string_t *output =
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
    string_t *output =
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
  int n_blocks = file_size / block_size;
  int remainder = ((file_size % block_size) == 0) ? 0 : 1;

  string_t *blocks = str_new_with_capacity(block_size + 1);
  if (blocks == NULL) {
    return NULL;
  }

  string_t *buf = str_new_with_capacity(block_size + 1);
  if (buf == NULL) {
    return NULL;
  }

  int n_read = -1;
  int n_appended = -1;

  n_read = fread(buf->str, sizeof(char), block_size, fp);
  if (n_read != block_size)
    fread_error_handler(filename, fp);
  buf->len += n_read;

  n_appended = str_append(blocks, buf->str);
  if (n_appended == -1) {
    exit(1);
  }

  printf("%d, %ld, %ld, %d, %ld\n", n_read, buf->len, blocks->len, n_appended,
         buf->capacity);
  str_clear(buf);
  printf("%ld, %ld\n", buf->len, blocks->len);

  for (int i = 1; i <= n_blocks + remainder; i++) {
    str_extend(buf, block_size);

    printf("Reading block (%d/%d)\n", i + 1, n_blocks + 1);

    n_read = fread(buf->str, sizeof(char), block_size, fp);
    if (n_read != block_size)
      fread_error_handler(filename, fp);
    buf->len += n_read;

    n_appended = str_append(blocks, buf->str);
    if (n_appended == -1) {
      exit(1);
    }

    printf("%d, %ld, %ld, %d, %ld\n", n_read, buf->len, blocks->len, n_appended,
           buf->capacity);

    str_clear(buf);
  }

  return blocks;
}