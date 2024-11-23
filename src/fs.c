#include <editor/string.h>
#include <util/fmt.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* 4 KB block size as standard for IO operations. I will use the maximum of
 * this and whatever the filesystem recommends upon calling fstat. */
#define IO_BUFSIZE 1024 * 128

/* Gets the recommended block size for IO (in bytes) from the filesystem or
 * return a default. */
long get_block_size(const struct stat *s) {
  if (s == NULL)
    return IO_BUFSIZE;

  blksize_t block_size = s->st_blksize;
  return block_size;
}

void file_close(const char *filename, FILE *fp) {
  if (fclose(fp) != 0) {
    char *error = strerror(errno);
    string_t const *output =
        str_fmt("Error opening file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL)
      puts(output->str);

    exit(1);
  }
}

/* Called when fread returns less bytes read than expected. */
void fread_error_handler(const char *filename, FILE *fp, string_t *blocks) {
  if (feof(fp) != 1) {
    return;
  }

  if (ferror(fp) != 0) {
    file_close(filename, fp);
    str_dealloc_heap(blocks);

    char *error = strerror(errno);

    string_t *output = str_fmt(
        "Error reading chunk from file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL) {
      puts(output->str);
      str_dealloc_heap(output);
      exit(1);
    }

    perror("Error reading chunk from file. Why");
    exit(1);
  }
}

string_t *read_file_to_eof(const char *filename) {
  if (filename == NULL)
    return NULL;

  FILE *fp = fopen(filename, "r");
  if (fp == NULL) {
    char *error = strerror(errno);
    string_t const *output =
        str_fmt("Error opening file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL)
      puts(output->str);

    exit(1);
  }

  int res = 0;
  struct stat s = {};

  res = fstat(fileno(fp), &s);
  if (res == -1) {
    perror("Error getting file info.");
    file_close(filename, fp);
    return NULL;
  }

  /* File size in bytes / block size = nblocks. Last block won't likely be full.
   */
  long block_size = get_block_size(&s);
  long file_size = s.st_size;
  int n_blocks = (int)(file_size / block_size);
  int remainder = ((file_size % block_size) == 0) ? 0 : 1;
  long n_read = -1;

  string_t block_string = {};
  str_new(&block_string);

  void *blocks_buf = malloc(sizeof(string_t));
  if (blocks_buf == NULL) {
    file_close(filename, fp);
    return NULL;
  }

  memcpy(blocks_buf, &block_string, sizeof(string_t));

  /* Handy cast to refer to the block string without needing to spam & operator.
   */
  string_t *blocks = (string_t *)blocks_buf;

  for (int i = 1; i <= n_blocks + remainder; i++) {
    char buf[block_size + 1];
    n_read = fread(buf, sizeof(char), block_size, fp);
    if (n_read != block_size) {
      fread_error_handler(filename, fp, blocks);
      break;
    }

    buf[n_read] = '\0';
    str_append(blocks, buf);
  }

  file_close(filename, fp);

  return blocks;
}