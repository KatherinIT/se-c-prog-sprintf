#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_OUTPUT_LENGTH 255
#define MAX_DIGITS 39

typedef struct
{
	uint64_t high;
	uint64_t low;
} int128_t;

static void parse_number(const char *number, int *base, bool *error, int128_t *value)
{
	*error = false;
	bool is_negative = false;
	value->high = 0;
	value->low = 0;

	if (*number == '-')
	{
		is_negative = true;
		number++;
	}

	// Determine the base based on the prefix (0x, 0b, 0o, or none)
	if (*number == '0')
	{
		if (tolower(number[1]) == 'x')
		{
			*base = 16;
			number += 2;
		}
		else if (tolower(number[1]) == 'b')
		{
			*base = 2;
			number += 2;
		}
		else if (isdigit(number[1]))
		{
			*base = 8;
			number++;
		}
		else
		{
			*base = 10;
		}
	}
	else
	{
		*base = 10;
	}

	while (*number)
	{
		char c = *number++;
		int digit = 0;

		if (isdigit(c))
		{
			digit = c - '0';
		}
		else if (isalpha(c))
		{
			digit = tolower(c) - 'a' + 10;
		}
		else
		{
			*error = true;
			return;
		}

		if (digit >= *base)
		{
			*error = true;
			return;
		}

		uint64_t temp_low = value->low * (*base) + digit;
		uint64_t carry = (value->low > UINT64_MAX / (*base)) || (temp_low < value->low);
		value->low = temp_low;
		value->high = value->high * (*base) + carry;
	}

	if (is_negative)
	{
		value->high = ~value->high;
		value->low = ~value->low + 1;
		if (value->low == 0)
		{
			value->high += 1;
		}
	}
}

static void int128_to_string(int128_t value, char *buffer, int base, bool uppercase)
{
	char temp[MAX_OUTPUT_LENGTH] = { 0 };
	int index = 0;

	bool is_negative = false;
	if (value.high & 0x8000000000000000ULL)	   // Check if the number is negative (sign bit set)
	{
		is_negative = true;
		value.high = ~value.high;
		value.low = ~value.low + 1;
		if (value.low == 0)
		{
			value.high += 1;
		}
	}

	do
	{
		int digit = value.low % base;
		temp[index++] = (digit < 10) ? (digit + '0') : (digit - 10 + (uppercase ? 'A' : 'a'));
		value.low /= base;
		if (value.low == 0 && value.high > 0)
		{
			value.low = value.high % base;
			value.high /= base;
		}
	} while (value.low > 0 || value.high > 0);

	if (is_negative)
	{
		temp[index++] = '-';
	}

	for (int i = 0; i < index; i++)
	{
		buffer[i] = temp[index - 1 - i];
	}
	buffer[index] = '\0';
}

void print(char *out_buf, const char *format, const char *number)
{
	if (format[0] != '%' || strlen(format) < 2)
	{
		snprintf(out_buf, MAX_OUTPUT_LENGTH, "Error: Invalid format string");
		return;
	}

	bool plus_flag = false, space_flag = false, left_align = false, zero_fill = false, alt_form = false;
	int width = 0;
	char specifier = '\0';
	int base = 10;
	bool uppercase = false;

	const char *ptr = format + 1;
	while (*ptr)
	{
		switch (*ptr)
		{
		case '+':
			plus_flag = true;
			break;
		case ' ':
			space_flag = true;
			break;
		case '-':
			left_align = true;
			break;
		case '0':
			zero_fill = true;
			break;
		case '#':
			alt_form = true;
			break;
		default:
			goto parse_width;
		}
		ptr++;
	}

parse_width:
	while (isdigit(*ptr))
	{
		width = width * 10 + (*ptr++ - '0');
	}

	if (*ptr == 'd' || *ptr == 'x' || *ptr == 'X' || *ptr == 'o' || *ptr == 'b')
	{
		specifier = *ptr++;
		if (specifier == 'x' || specifier == 'X')
		{
			base = 16;
			uppercase = (specifier == 'X');
		}
		else if (specifier == 'o')
		{
			base = 8;
		}
		else if (specifier == 'b')
		{
			base = 2;
		}
	}
	else if (*ptr == 'd')
	{
		base = 10;
	}
	else
	{
		snprintf(out_buf, MAX_OUTPUT_LENGTH, "Error: Unsupported format specifier");
		return;
	}

	int error = 0;
	int128_t value;
	parse_number(number, &base, &error, &value);
	if (error)
	{
		snprintf(out_buf, MAX_OUTPUT_LENGTH, "Error: Invalid number format");
		return;
	}

	char number_buffer[MAX_OUTPUT_LENGTH] = { 0 };
	int128_to_string(value, number_buffer, base, uppercase);

	// Handling alternative format (prefixes for binary, octal, hexadecimal)
	char prefix[3] = { 0 };
	int prefix_len = 0;
	if (alt_form)
	{
		if (base == 2)
		{
			strcpy(prefix, "0b");	 // binary prefix
			prefix_len = 2;
		}
		else if (base == 8)
		{
			strcpy(prefix, "0");	// octal prefix
			prefix_len = 1;
		}
		else if (base == 16)
		{
			strcpy(prefix, uppercase ? "0X" : "0x");	// hex prefix
			prefix_len = 2;
		}
	}

	// Handling the sign
	char sign = 0;
	if (value.high < 0 || (value.low < 0 && value.high == 0))
	{
		if (plus_flag)
			sign = '+';
		else if (space_flag)
			sign = ' ';
	}

	int len = strlen(number_buffer) + prefix_len + (sign ? 1 : 0);
	int padding = (width > len) ? width - len : 0;

	char *res_ptr = out_buf;

	// Padding before the number
	if (!left_align)
	{
		char pad_char = zero_fill ? '0' : ' ';
		for (int i = 0; i < padding; i++)
		{
			*res_ptr++ = pad_char;
		}
	}

	// Adding the sign
	if (sign)
		*res_ptr++ = sign;

	// Adding the prefix (0b, 0, 0x, etc.)
	if (prefix[0])
	{
		strcpy(res_ptr, prefix);
		res_ptr += prefix_len;
	}

	// Copying the number
	strcpy(res_ptr, number_buffer);
	res_ptr += strlen(number_buffer);

	// Padding after the number
	if (left_align)
	{
		for (int i = 0; i < padding; i++)
		{
			*res_ptr++ = ' ';
		}
	}

	*res_ptr = '\0';
}
