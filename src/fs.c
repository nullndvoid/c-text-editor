#include <editor/editor.h>
#include <editor/fs.h>
#include <editor/string.h>
#include <stdint.h>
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

    err_log("Error closing file at `%s`. Why: %s.\n", filename, error);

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

/* Called when fread returns less bytes read than expected, however this is also
 * called by fputs in the `copy_file` function, in which case `blocks` is null.
 */
void fread_error_handler(const char *filename, FILE *stream, string_t *blocks) {
  if (feof(stream) != 1) {
    return;
  }

  if (ferror(stream) != 0) {
    file_close(filename, stream);
    str_dealloc(blocks);

    char *error = strerror(errno);

    err_log("Error reading chunk from file at `%s`. Why: %s.\n", filename,
            error);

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

status_t read_line_from_file(const char *filename, string_t *line,
                             uint64_t line_no) {
  struct stat fs_stat = {};

  FILE *stream = fopen(filename, "r");
  if (stream == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for reads at `%s`. Why: `%s`", filename, error);

    return INVALID_ARGUMENT;
  }

  if (fstat(fileno(stream), &fs_stat) != 0) {
    err_log("Could not get fs stat for reading from stream at `%s` (line %d).",
            "", line_no);

    return INVALID_ARGUMENT;
  }

  int bufsize = get_block_size(&fs_stat);
  char buf[bufsize];
  char *line_buf;
  uint64_t current_line = 1;

  /* Read lines until we get to the line we want. */
  while ((line_buf = fgets(buf, IO_BUFSIZE, stdin)) != NULL &&
         current_line <= line_no) {
    current_line++;
  }

  /* If the user hits EOF, return an empty string. */
  if (line_buf == NULL) {
    fread_error_handler(filename, stream, NULL);
    line_buf = "";
  }

  return str_append(line, line_buf);
}

status_t copy_file(const char *src, const char *dest) {
  FILE *source = fopen(src, "r");
  if (source == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for reads at `%s`. Why: `%s`", src, error);

    return INVALID_ARGUMENT;
  }

  struct stat fs_stat = {};
  int res = 0;
  int bufsize;

  res = fstat(fileno(source), &fs_stat);
  if (res == -1) {
    bufsize = IO_BUFSIZE;
  } else {
    bufsize = get_block_size(&fs_stat);
  }

  FILE *dest_fp = fopen(dest, "w");
  if (dest_fp == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for writes at `%s`. Why: `%s`", dest, error);

    return INVALID_ARGUMENT;
  }

  char buf[bufsize];
  char *line;
  int written;

  while ((line = fgets(buf, bufsize, source)) != NULL) {
    written = fputs(line, dest_fp);
    if (written < 0) {
      err_log("Could not write to file at `%s`. Why: `%s`", dest,
              strerror(errno));

      return FILE_WRITE_FAILED;
    }
  }

  if (line == NULL) {
    /* Exits if an error occurred but ignores EOF. */
    fread_error_handler(src, source, NULL);
  }

  file_close(src, source);
  file_close(dest, dest_fp);

  return SUCCESS;
}

status_t create_file(const char *filename) {
  FILE *file = fopen(filename, "w");
  if (file == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for writes at `%s`. Why: `%s`", filename,
            error);

    return FILE_WRITE_FAILED;
  }

  if (fclose(file) != 0) {
    err_log("Error closing file at `%s`. Why: `%s`", filename, strerror(errno));

    return OTHER_IO;
  }

  return SUCCESS;
}

status_t delete_file(const char *filename) {
  if (remove(filename) != 0) {
    char *error = strerror(errno);
    err_log("Error deleting file at `%s`. Why: `%s`", filename, error);

    return OTHER_IO;
  }

  return SUCCESS;
}

/* Saves the contents of a line buffer to its file at `dest`. Skipping appending
 * newlines at the end and `skip_me` if given. */
status_t save_lines_to_file(string_list_t *lines, const char *dest,
                            uint64_t skip_me) {
  FILE *file = fopen(dest, "w");
  if (file == NULL) {
    char *error = strerror(errno);
    err_log("Error opening file for writes at `%s`. Why: `%s`", dest, error);

    return FILE_WRITE_FAILED;
  }

  for (size_t i = 0; i < lines->len; i++) {
    string_t *line = lines->strings[i];
    status_t ret = SUCCESS;

    /* Append a newline if this is not the last line or we are skipping it. */
    if (i != lines->len - 1 && (i != skip_me - 1)) {
      ret = str_append(line, "\n");
    }

    if (ret != SUCCESS) {
      return ret;
    }

    int written = fputs(line->str, file);
    if (written < 0) {
      err_log("Could not write to file at `%s`. Why: `%s`", dest,
              strerror(errno));

      return FILE_WRITE_FAILED;
    }
  }

  file_close(dest, file);

  return SUCCESS;
}