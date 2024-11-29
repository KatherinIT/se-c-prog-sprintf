#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "number_conversion.h"

int parse_number(const char *str, int128_t *result) {
    memset(result, 0, sizeof(int128_t));
    if (!str || !*str) return 0;

    int base = 10;
    if (str[0] == '-') {
        result->is_negative = 1;
        str++;
    }

    if (str[0] == '0') {
        switch (str[1]) {
            case 'x': case 'X': base = 16; str += 2; break;
            case 'o': base = 8; str += 2; break;
            case 'b': base = 2; str += 2; break;
            default: base = 10; break;
        }
    }

    while (*str) {
        char c = *str++;
        int digit = 0;

        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
        else return 0;

        if (digit >= base) return 0;

        uint64_t carry = result->low >> 60;
        result->low = (result->low << 4) | (digit & 0xF);
        result->high = (result->high << 4) | carry;

        if (result->high & 0x8000000000000000ULL) return 0; // Overflow
    }

    if (result->is_negative) {
        result->low = ~result->low + 1;
        result->high = ~result->high + (result->low == 0);
    }

    return 1;
}

void convert_to_base(int128_t value, int base, char *out_buf, size_t buf_size) {
    static const char digits[] = "0123456789abcdef";
    char buf[256];
    size_t idx = 255;

    buf[idx--] = '\0';
    uint64_t low = value.low;
    uint64_t high = value.high;
    int is_negative = value.is_negative;

    do {
        uint64_t mod = low % base;
        low = low / base;
        if (high > 0) {
            mod += (high % base) * (0x10000000000000000ULL % base);
            high = high / base;
        }
        buf[idx--] = digits[mod];
    } while (low > 0 || high > 0);

    if (is_negative) buf[idx--] = '-';

    strncpy(out_buf, &buf[idx + 1], buf_size - 1);
    out_buf[buf_size - 1] = '\0';
}
