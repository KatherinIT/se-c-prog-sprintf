#ifndef NUMBER_CONVERSION_H
#define NUMBER_CONVERSION_H

#include <stdint.h>

typedef struct {
    uint64_t low;
    uint64_t high;
    int is_negative;
} int128_t;

int parse_number(const char *str, int128_t *result);
void convert_to_base(int128_t value, int base, char *out_buf, size_t buf_size);

#endif // NUMBER_CONVERSION_H
