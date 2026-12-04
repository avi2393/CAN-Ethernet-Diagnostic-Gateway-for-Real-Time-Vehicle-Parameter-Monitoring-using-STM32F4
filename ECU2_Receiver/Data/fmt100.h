/* fmt100.h - value*100 -> "27.43" (no float printf needed) */
#ifndef FMT100_H
#define FMT100_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

static inline void Fmt100(char *out, size_t n, int32_t v)
{
  int32_t a = (v < 0) ? -v : v;
  snprintf(out, n, "%s%ld.%02ld", (v < 0) ? "-" : "", (long)(a / 100), (long)(a % 100));
}

#endif /* FMT100_H */
