#ifndef __UTIL_MISC_H__
#define __UTIL_MISC_H__

#define ctrl(x) ((x)&0x1f)
#define max(x, y) ((x > y) ? x : y)
#define min(x, y) ((x < y) ? x : y)

int int_width(int num, int radix);

#endif