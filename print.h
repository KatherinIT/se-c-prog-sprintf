#ifndef PRINT_H
#define PRINT_H

typedef struct
{
	unsigned char bytes[16];
} my_int128;

my_int128 parse_number(const char *str);
void int128_negate(my_int128 *value);
void to_string(my_int128 value, char *buffer, int base);

void print(char *out_buf, const char *format, const char *number);
int is_valid_format(const char *format);
int is_valid_number(const char *number);

#endif
