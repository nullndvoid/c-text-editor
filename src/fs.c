#include <editor/editor.h>
#include <editor/fs.h>
#include <editor/string.h>
#include <util/error.h>
#include <util/fmt.h>

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* 4 KB block size as standard for IO operations. I will use the maximum of
 * this and whatever the filesystem recommends upon calling fstat. */
#define IO_BUFSIZE 1024 * 128

/* Gets the recommended block size for IO (in bytes) from the filesystem or
 * return a default. */
long get_block_size(const struct stat *fs_stat) {
  if (fs_stat == NULL) {
    return IO_BUFSIZE;
  }

  blksize_t block_size = fs_stat->st_blksize;
  return block_size;
}

void file_close(const char *filename, FILE *stream) {
  if (fclose(stream) != 0) {
    char *error = strerror(errno);
    string_t const *output =
        str_fmt("Error opening file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL) {
      puts(output->str);
    }

    exit(1);
  }
}

/* Prints a formatted error message and exits by returning NULL. return
 * `die(fmt, arg1, arg2, ...);` */
void *die(const char *fmt, ...) {
  va_list var_args;

  va_start(var_args, fmt);
  string_t *output = str_fmt(fmt, var_args);
  if (output != NULL) {
    puts(output->str);
    str_dealloc(output);
  }
  va_end(var_args);

  return NULL;
}

/* Called when fread returns less bytes read than expected. */
void fread_error_handler(const char *filename, FILE *stream, string_t *blocks) {
  if (feof(stream) != 1) {
    return;
  }

  if (ferror(stream) != 0) {
    file_close(filename, stream);
    str_dealloc(blocks);

    char *error = strerror(errno);

    string_t *output = str_fmt(
        "Error reading chunk from file at `%s`. Why: %s.\n", filename, error);

    if (output != NULL) {
      puts(output->str);
      str_dealloc(output);
      exit(1);
    }

    perror("Error reading chunk from file. Why");
    exit(1);
  }
}

string_t *read_file_to_eof(const char *filename) {
  if (filename == NULL) {
    return NULL;
  }

  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    char *error = strerror(errno);
    return die("Error opening file at `%s`. Why: %s.\n", filename, error);
  }

  int res = 0;
  struct stat fs_stat = {};

  res = fstat(fileno(file), &fs_stat);
  if (res == -1) {
    perror("Error getting file info.");
    file_close(filename, file);
    return NULL;
  }

  /* Return if the file is actually a directory. */
  if (S_ISDIR(fs_stat.st_mode)) {
    return die("Error opening file at `%s` because it is a directory.\n",
               filename);
  }

  if (S_ISBLK(fs_stat.st_mode) || S_ISCHR(fs_stat.st_mode)) {
    return die("Error opening file at `%s` because it is a block or character "
               "device.\n",
               filename);
  }

  if (S_ISREG(fs_stat.st_mode) != 1) {
    return die("Error opening file at `%s` because it is not a regular file.\n",
               filename);
  }

  /* File size in bytes / block size = nblocks. Last block won't likely be full.
   */
  size_t block_size = get_block_size(&fs_stat);
  long file_size = fs_stat.st_size;

  int n_blocks = (int)(file_size / block_size);
  int remainder = ((file_size % block_size) == 0) ? 0 : 1;
  size_t n_read = -1;

  string_t block_string = {};
  str_new(&block_string);

  void *blocks_buf = malloc(sizeof(string_t));
  if (blocks_buf == NULL) {
    file_close(filename, file);
    return NULL;
  }

  memcpy(blocks_buf, &block_string, sizeof(string_t));

  /* Handy cast to refer to the block string without needing to spam & operator.
   */
  string_t *blocks = (string_t *)blocks_buf;
  blocks->heap_allocated = true;

  /* Handle blank files. */
  if (file_size == 0) {
    int ret = str_append(blocks, "");
    if (ret == -1) {
      file_close(filename, file);
      str_dealloc(blocks);

      return NULL;
    }

    file_close(filename, file);
    return blocks;
  }

  for (int i = 1; i <= n_blocks + remainder; i++) {
    char buf[block_size + 1];
    n_read = fread(buf, sizeof(char), block_size, file);
    if (n_read != block_size) {
      fread_error_handler(filename, file, blocks);
    }

    buf[n_read] = '\0';
    str_append(blocks, buf);
  }

  file_close(filename, file);

  return blocks;
}

status_t read_file_to_line_buffer(const char *filename,
                                  string_list_t *line_buffer) {
  string_t *contents = read_file_to_eof(filename);
  if (contents == NULL) {
    return NULL_PTR; // TODO: Add an enum value for file not existing.
  }

  status_t status = INVALID_ARGUMENT;
  status = str_split(contents, '\n', line_buffer);

  if (status != SUCCESS) {
    str_dealloc(contents);
    return status;
  }

  /* TODO: Store file/buffer metadata in a struct before wiping this. Note that
   * the initial file size = contents->len. */
  str_dealloc(contents);

  return SUCCESS;
}

status_t copy_file(const char *filename, const char *destination) {
  FILE *source = fopen(filename, "r");
  if (source == NULL) {
    char *error = strerror(errno);
    trace_exit(clean_up, "Error opening file for reads at `%s`. Why: `%s`",
               filename, error);
  }

  FILE *dest = fopen(destination, "w");
  if (dest == NULL) {
    char *error = strerror(errno);
    trace_exit(clean_up, "Error opening file for writes at `%s`. Why: `%s`",
               destination, error);
  }

  return SUCCESS;
}