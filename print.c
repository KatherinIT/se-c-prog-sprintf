#include "print.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX_OUT_LEN 255

__int128 parse_number(const char *number, int *error)
{
	*error = 0;
	int is_negative = (number[0] == '-');
	if (is_negative)
		number++;

	int base = 10;
	if (number[0] == '0')
	{
		if (number[1] == 'x' || number[1] == 'X')
		{
			base = 16;
			number += 2;
		}
		else if (number[1] == 'b' || number[1] == 'B')
		{
			base = 2;
			number += 2;
		}
		else if (isdigit(number[1]))
		{
			base = 8;
			number++;
		}
	}

	__int128 value = 0;
	while (*number)
	{
		if (isdigit(*number))
		{
			value = value * base + (*number - '0');
		}
		else if (isalpha(*number))
		{
			value = value * base + (tolower(*number) - 'a' + 10);
		}
		else
		{
			*error = 1;
			return 0;
		}
		number++;
	}

	if (is_negative)
	{
		value = ~value + 1;
	}

	return value;
}

void int_to_str(__int128 num, char *buffer, int base, int uppercase)
{
	const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
	char temp[129];
	int i = 0;
	int is_negative = (num < 0 && base == 10);

	if (is_negative)
		num = -num;

	do
	{
		temp[i++] = digits[num % base];
		num /= base;
	} while (num > 0);

	if (is_negative)
		temp[i++] = '-';

	temp[i] = '\0';

	int j = 0;
	while (i > 0)
	{
		buffer[j++] = temp[--i];
	}
	buffer[j] = '\0';
}

void print(char *out_buf, const char *format, const char *number)
{
	char temp[129] = { 0 };
	char prefix[3] = { 0 };
	int width = 0;
	int align_left = 0;
	int show_sign = 0;
	int space_sign = 0;
	int zero_pad = 0;
	int alt_form = 0;
	char specifier = 0;
	int base = 10;
	int uppercase = 0;

	const char *p = format;
	if (*p++ != '%')
	{
		fprintf(stderr, "Error: Invalid format string\n");
		return;
	}

	// Process flags
	while (*p)
	{
		switch (*p)
		{
		case '-':
			align_left = 1;
			break;
		case '+':
			show_sign = 1;
			break;
		case ' ':
			space_sign = 1;
			break;
		case '0':
			zero_pad = 1;
			break;
		case '#':
			alt_form = 1;
			break;
		default:
			break;
		}
		p++;
	}

	// Process width
	while (isdigit(*p))
	{
		width = width * 10 + (*p - '0');
		p++;
	}

	// Process specifiers (base types)
	if (strchr("bodxX", *p))
	{
		specifier = *p;
		if (specifier == 'b')
			base = 2;
		else if (specifier == 'o')
			base = 8;
		else if (specifier == 'x' || specifier == 'X')
		{
			base = 16;
			uppercase = (specifier == 'X');
		}
	}
	else if (*p == 'd')
	{
		base = 10;
	}
	else
	{
		fprintf(stderr, "Error: Unsupported format specifier\n");
		return;
	}

	// Parse the number
	int error = 0;
	__int128 value = parse_number(number, &error);
	if (error)
	{
		fprintf(stderr, "Error: Invalid number\n");
		return;
	}

	// Convert the number to a string
	int_to_str(value, temp, base, uppercase);

	// Handle alternate form (prefixes)
	if (alt_form)
	{
		if (base == 2)
			strcpy(prefix, "0b");
		else if (base == 8)
			strcpy(prefix, "0");
		else if (base == 16)
			strcpy(prefix, uppercase ? "0X" : "0x");
	}

	// Handle signs
	char sign = 0;
	if (value >= 0)
	{
		if (show_sign)
			sign = '+';
		else if (space_sign)
			sign = ' ';
	}

	// Calculate the final length and padding
	int len = strlen(temp) + strlen(prefix) + (sign ? 1 : 0);
	int padding = (width > len) ? width - len : 0;

	// Pointer to the result buffer
	char *res_ptr = out_buf;

	// Add padding (if any) before the number
	if (!align_left)
	{
		char pad_char = zero_pad ? '0' : ' ';
		for (int i = 0; i < padding; i++)
		{
			*res_ptr++ = pad_char;
		}
	}

	// Add sign
	if (sign)
		*res_ptr++ = sign;

	// Add the prefix (e.g., "0x", "0b")
	if (prefix[0])
	{
		strncpy(res_ptr, prefix, sizeof(prefix) - 1);
		res_ptr += strlen(prefix);
	}

	// Add the number itself
	strncpy(res_ptr, temp, sizeof(temp) - 1);
	res_ptr += strlen(temp);

	// Add padding (if any) after the number
	if (align_left)
	{
		for (int i = 0; i < padding; i++)
		{
			*res_ptr++ = ' ';
		}
	}

	*res_ptr = '\0';
}
