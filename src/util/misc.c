#include <util/misc.h>

int int_width_r(int num, int radix) {
  if (num == 0) {
    return 0;
  }

  return int_width_r((num / radix), radix) + 1;
}

int int_width(int num, int radix) {
  if (num == 0) {
    return 1;
  }

  return int_width_r(num, radix);
}