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

static void add_one(my_int128 *number)
{
	unsigned char carry = 1;
	for (int i = 15; i >= 0; --i)
	{
		unsigned char result = number->bytes[i] + carry;
		carry = (result < number->bytes[i]) ? 1 : 0;
		number->bytes[i] = result;
	}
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
			unsigned short cur = result.bytes[i] * base + carry;
			result.bytes[i] = cur & 0xFF;
			carry = cur >> 8;
		}

		str++;
	}

	if (is_negative)
	{
		negate_int128(&result);
	}

	return result;
}

void negate_int128(my_int128 *number)
{
	for (int i = 0; i < 16; ++i)
	{
		number->bytes[i] = ~number->bytes[i];
	}
	add_one(number);
}

void to_string(my_int128 value, char *buffer, int base)
{
	const char digits[] = "0123456789abcdef";
	char temp[128] = { 0 };
	int is_negative = (value.bytes[0] & 0x80) != 0;

	if (is_negative)
	{
		negate_int128(&value);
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

static void ex_strappend(char *dest, char c)
{
	while (*dest)
	{
		dest++;
	}
	*dest++ = c;
	*dest = '\0';
}

static int ex_strlen(const char *str)
{
	int lenght = 0;
	while (str[lenght] != '\0')
	{
		lenght++;
	}
	return lenght;
}

static void format_number(char *output_buffer, my_int128 value, int base, const char *format_flags, int field_width, char format_specifier)
{
	char temp_buffer[256] = { 0 };
	char sign_char = 0;
	int zero_padding_enabled = 0;
	int left_alignment_enabled = 0;
	int prefix_enabled = 0;
	int is_uppercase_format = format_specifier == 'X';

	// Parse the format flags
	while (*format_flags)
	{
		if (*format_flags == '+')
			sign_char = '+';
		else if (*format_flags == ' ')
			sign_char = (sign_char == 0) ? ' ' : sign_char;
		else if (*format_flags == '0')
			zero_padding_enabled = 1;
		else if (*format_flags == '-')
			left_alignment_enabled = 1;
		else if (*format_flags == '#')
			prefix_enabled = 1;
		format_flags++;
	}

	// Convert the value to string
	to_string(value, temp_buffer, base);

	char *number_str = temp_buffer;
	if (temp_buffer[0] == '-')
	{
		sign_char = '-';
		number_str++;
	}

	int number_length = ex_strlen(number_str);
	int total_length = number_length + (sign_char ? 1 : 0);
	int prefix_length = 0;

	if (prefix_enabled)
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
	int padding_length = (field_width > total_length) ? (field_width - total_length) : 0;

	char formatted_string[256] = { 0 };

	// Handle zero padding if needed
	if (zero_padding_enabled && !left_alignment_enabled)
	{
		if (sign_char)
		{
			ex_strappend(formatted_string, sign_char);
			sign_char = 0;
		}
		if (prefix_enabled)
		{
			if (is_uppercase_format)
				strcat(formatted_string, "0X");
			else
				strcat(formatted_string, "0x");
			prefix_enabled = 0;
		}
		for (int i = 0; i < padding_length; ++i)
			ex_strappend(formatted_string, '0');
	}
	// Handle left padding
	else if (!left_alignment_enabled)
	{
		for (int i = 0; i < padding_length; ++i)
			ex_strappend(formatted_string, ' ');
	}

	if (sign_char)
		ex_strappend(formatted_string, sign_char);

	if (prefix_enabled)
	{
		if (base == 16)
		{
			if (is_uppercase_format)
				strcat(formatted_string, "0X");
			else
				strcat(formatted_string, "0x");
		}
		else if (base == 8)
			ex_strappend(formatted_string, '0');
		else if (base == 2)
			strcat(formatted_string, "0b");
	}

	// Convert to uppercase if necessary
	if (is_uppercase_format)
	{
		for (char *p = number_str; *p; ++p)
		{
			if (*p >= 'a' && *p <= 'f')
				*p -= 32;
		}
	}

	strcat(formatted_string, number_str);

	// Handle left alignment if needed
	if (left_alignment_enabled)
	{
		for (int i = 0; i < padding_length; ++i)
			ex_strappend(formatted_string, ' ');
	}

	strcpy(output_buffer, formatted_string);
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
		ex_strappend(flags, *fmt);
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

	while (*format == '+' || *format == '-' || *format == '0' || *format == '#' || *format == ' ')
	{
		format++;
	}
	while (isdigit(*format))
	{
		format++;
	}

	if (*format == 'o' || *format == 'x' || *format == 'X' || *format == 'd' || *format == 'b')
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
