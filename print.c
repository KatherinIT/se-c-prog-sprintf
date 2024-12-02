#include "print.h"

#include "errors.h"

#include <ctype.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

static int char_to_digit(char c)
{
	if (isdigit(c))
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

static void increment_int128(my_int128 *value)
{
	unsigned char carry = 1;
	for (int i = 15; i >= 0; --i)
	{
		unsigned char result = value->bytes[i] + carry;
		carry = (result < value->bytes[i]) ? 1 : 0;
		value->bytes[i] = result;
	}
}
void int128_negate(my_int128 *value)
{
	for (int i = 0; i < 16; ++i)
	{
		value->bytes[i] = ~value->bytes[i];
	}
	increment_int128(value);
}

my_int128 parse_number(const char *str)
{
	my_int128 result;
	memset(&result, 0, sizeof(result));
	int is_negative = 0;
	int base = 10;

	if (str[0] == '-')
	{
		is_negative = 1;
		str++;
	}

	if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X'))
	{
		base = 16;
		str += 2;
	}
	else if (str[0] == '0' && (str[1] == 'b' || str[1] == 'B'))
	{
		base = 2;
		str += 2;
	}
	else if (str[0] == '0' && isdigit(str[1]))
	{
		base = 8;
		str++;
	}

	while (*str)
	{
		int digit = char_to_digit(*str);
		if (digit < 0 || digit >= base)
		{
			print_error(ERR_INVALID_NUMBER);
			return result;
		}

		int carry = digit;
		for (int i = 15; i >= 0; --i)
		{
			unsigned short curr = result.bytes[i] * base + carry;
			result.bytes[i] = curr & 0xFF;
			carry = curr >> 8;
		}

		str++;
	}
	if (is_negative)
	{
		int128_negate(&result);
	}
	return result;
}

void to_string(my_int128 value, char *buffer, int base)
{
	const char digits[] = "0123456789abcdef";
	char temp[128] = { 0 };
	int is_negative = (value.bytes[0] & 0x80) != 0;

	if (is_negative)
	{
		int128_negate(&value);
	}

	int index = 126;
	temp[127] = '\0';

	while (1)
	{
		unsigned int remainder = 0;
		for (int i = 0; i < 16; ++i)
		{
			unsigned short cur = (remainder << 8) | value.bytes[i];
			value.bytes[i] = cur / base;
			remainder = cur % base;
		}

		temp[index--] = digits[remainder];

		int is_zero = 1;
		for (int i = 0; i < 16; ++i)
			if (value.bytes[i] != 0)
				is_zero = 0;

		if (is_zero)
			break;
	}

	if (is_negative)
		temp[index--] = '-';

	strcpy(buffer, &temp[index + 1]);
}

static int string_length(const char *str)
{
	int len = 0;
	while (str[len] != '\0')
	{
		len++;
	}
	return len;
}

static void append_char(char *dest, char c)
{
	while (*dest)
	{
		dest++;
	}
	*dest++ = c;
	*dest = '\0';
}

static void format_number(char *out_buf, my_int128 value, int base, const char *flags, int width, char specifier)
{
	char temp[256] = { 0 };
	char sign = 0;
	int zero_padding = 0;
	int left_justify = 0;
	int prefix = 0;
	int is_uppercase = specifier == 'X';

	while (*flags)
	{
		if (*flags == '+')
			sign = '+';
		else if (*flags == ' ')
			sign = (sign == 0) ? ' ' : sign;
		else if (*flags == '0')
			zero_padding = 1;
		else if (*flags == '-')
			left_justify = 1;
		else if (*flags == '#')
			prefix = 1;
		flags++;
	}

	to_string(value, temp, base);

	char *number = temp;
	if (temp[0] == '-')
	{
		sign = '-';
		number++;
	}

	int num_length = string_length(number);
	int total_length = num_length + (sign ? 1 : 0);
	int prefix_length = 0;

	if (prefix)
	{
		if (base == 16)
		{
			prefix_length = 2;
		}
		else if (base == 8)
		{
			prefix_length = 1;
		}
		else if (base == 2)
		{
			prefix_length = 2;
		}
	}

	total_length += prefix_length;
	int padding = (width > total_length) ? (width - total_length) : 0;

	char formatted[256] = { 0 };

	if (zero_padding && !left_justify)
	{
		if (sign)
		{
			append_char(formatted, sign);
			sign = 0;
		}
		if (prefix)
		{
			if (is_uppercase)
				strcat(formatted, "0X");
			else
				strcat(formatted, "0x");
			prefix = 0;
		}
		for (int i = 0; i < padding; ++i)
			append_char(formatted, '0');
	}
	else if (!left_justify)
	{
		for (int i = 0; i < padding; ++i)
			append_char(formatted, ' ');
	}

	if (sign)
		append_char(formatted, sign);

	if (prefix)
	{
		if (base == 16)
		{
			if (is_uppercase)
				strcat(formatted, "0X");
			else
				strcat(formatted, "0x");
		}
		else if (base == 8)
			append_char(formatted, '0');
		else if (base == 2)
			strcat(formatted, "0b");
	}

	if (is_uppercase)
	{
		for (char *p = number; *p; ++p)
		{
			if (*p >= 'a' && *p <= 'f')
				*p -= 32;
		}
	}

	strcat(formatted, number);

	if (left_justify)
	{
		for (int i = 0; i < padding; ++i)
			append_char(formatted, ' ');
	}

	strcpy(out_buf, formatted);
}

void print(char *out_buf, const char *format, const char *number)
{
	my_int128 value = parse_number(number);
	char flags[16] = { 0 };
	int width = 0;
	char specifier = 0;

	const char *fmt = format;
	if (*fmt++ != '%')
	{
		strcpy(out_buf, "Error");
		return;
	}

	while (*fmt == '+' || *fmt == '-' || *fmt == ' ' || *fmt == '#' || *fmt == '0')
	{
		append_char(flags, *fmt);
		fmt++;
	}

	while (isdigit(*fmt))
	{
		width = width * 10 + (*fmt - '0');
		fmt++;
	}

	specifier = *fmt;
	int base = 10;
	if (specifier == 'x' || specifier == 'X')
		base = 16;
	else if (specifier == 'o')
		base = 8;
	else if (specifier == 'b')
		base = 2;

	if (specifier != 'd' && specifier != 'x' && specifier != 'X' && specifier != 'o' && specifier != 'b')
	{
		print_error(ERR_INVALID_FORMAT);
		return;
	}

	format_number(out_buf, value, base, flags, width, specifier);
}

int is_valid_format(const char *format)
{
	if (*format != '%')
	{
		return 0;
	}
	format++;

	while (*format == '+' || *format == '-' || *format == ' ' || *format == '#' || *format == '0')
	{
		format++;
	}

	while (isdigit(*format))
	{
		format++;
	}

	if (*format == 'd' || *format == 'x' || *format == 'X' || *format == 'o' || *format == 'b')
	{
		return *(format + 1) == '\0';
	}

	return 0;
}

int is_valid_number(const char *number)
{
	if (!number || !*number)
		return 0;

	if (*number == '-' || *number == '+')
		number++;

	if (*number == '0')
	{
		if (*(number + 1) == 'x' || *(number + 1) == 'X')
			number += 2;
		else if (*(number + 1) == 'b' || *(number + 1) == 'B')
			number += 2;
		else
			number++;
	}

	while (*number)
	{
		if (!isdigit(*number) && !strchr("abcdefABCDEF", *number))
			return 0;
		number++;
	}

	return 1;
}
