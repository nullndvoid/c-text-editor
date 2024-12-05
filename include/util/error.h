#ifndef __UTIL_ERROR_H__
#define __UTIL_ERROR_H__

/* Error codes for various functions used in this program. */
typedef enum editor_api_errors {
  SUCCESS = 0,
  MEMORY_ALLOCATION_FAILED = 1,
  NULL_PTR = 2,
  INVALID_ARGUMENT = 3,
  FILE_DOES_NOT_EXIST = 4,
  FILE_WRITE_FAILED = 5,
  OTHER_IO = 6
} status_t;

#endif