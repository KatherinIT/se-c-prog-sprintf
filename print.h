#ifndef PRINT_H
#define PRINT_H

typedef struct
{
	unsigned char bytes[16];
} int128_t;

int128_t parse_number(const char *str);
void negate_int128(int128_t *value);
void int128_to_string(int128_t value, char *buffer, int base);

void print(char *out_buf, const char *format, const char *number);
int is_valid_format(const char *format);
int is_valid_number(const char *number);

#endif
