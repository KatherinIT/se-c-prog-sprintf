#ifndef FORMAT_H
#define FORMAT_H

#include <stddef.h>
#include "number_conversion.h"

#define FLAG_LEFT  1
#define FLAG_PLUS  2
#define FLAG_SPACE 4
#define FLAG_ZERO  8
#define FLAG_ALT   16

int format_string(char *out_buf, size_t buf_size, const char *format, int128_t value);

#endif // FORMAT_H
