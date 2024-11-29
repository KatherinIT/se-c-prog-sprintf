#include "print.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_OUTPUT_LENGTH 255

// A structure to hold a 128-bit integer using two 64-bit integers
typedef struct
{
	uint64_t high;
	uint64_t low;
} Int128;

// A structure to hold the result of the division (quotient and remainder)
typedef struct
{
	Int128 quotient;
	uint8_t remainder;
} DivResult;

// Function to divide a 128-bit integer by a base
static DivResult divide_uint128_by_base(Int128 num, uint8_t base)
{
	Int128 quotient = { 0, 0 };
	uint8_t remainder = 0;

	// processing bits from higher to lower
	for (int i = 127; i >= 0; i--)
	{
		// get the i-th bit of number
		uint8_t bit;
		if (i >= 64)
		{
			bit = (num.high >> (i - 64)) & 1;
		}
		else
		{
			bit = (num.low >> i) & 1;
		}

		// move remainder left
		remainder = (remainder << 1) | bit;

		// remainder >= base, subtract base and set the corresponding bit in the quotient
		if (remainder >= base)
		{
			remainder -= base;
			if (i >= 64)
			{
				quotient.high |= ((uint64_t)1 << (i - 64));
			}
			else
			{
				quotient.low |= ((uint64_t)1 << i);
			}
		}
	}

	DivResult res = { quotient, remainder };
	return res;
}

// Function to parse the number string and convert it to Int128
static Int128 parse_number(const char *number, int *base, bool *error)
{
	*error = false;
	bool is_negative = false;
	Int128 value = { 0, 0 };

	if (*number == '-')
	{
		is_negative = true;
		number++;
	}

	if (number[0] == '0')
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
			return value;
		}

		if (digit >= *base)
		{
			*error = true;
			return value;
		}

		// Perform the number parsing step by step
		if (value.high == 0 && value.low <= (UINT64_MAX / *base))
		{
			value.low = value.low * (*base) + digit;
		}
		else if (value.high < UINT64_MAX)
		{
			if (value.low > (UINT64_MAX / *base))
			{
				value.high = value.high * (*base) + (value.low / (*base));
				value.low = value.low % (*base) + digit;
			}
			else
			{
				value.low = value.low * (*base) + digit;
			}
		}
		else
		{
			*error = true;
			return value;
		}
	}

	if (is_negative)
	{
		// We can't directly handle negative Int128 in unsigned types,
		// so negative handling must be done at the string formatting step.
		value.high = ~value.high + 1;
		value.low = ~value.low + 1;
	}

	return value;
}

// Function to convert Int128 to string based on base
static void int128_to_string(Int128 value, char *buffer, int base, bool uppercase)
{
	char temp[MAX_OUTPUT_LENGTH] = { 0 };
	int index = 0;

	// Handle negative numbers by adjusting the sign during conversion
	bool is_negative = (value.high & (1ULL << 63)) != 0;
	if (is_negative)
	{
		// Convert the Int128 to positive value for conversion
		value.high = ~value.high;
		value.low = ~value.low;
	}

	do
	{
		DivResult res = divide_uint128_by_base(value, base);
		int digit = res.remainder;
		temp[index++] = (digit < 10) ? (digit + '0') : (digit - 10 + (uppercase ? 'A' : 'a'));
		value = res.quotient;
	} while (value.high != 0 || value.low != 0);

	if (is_negative)
	{
		temp[index++] = '-';
	}

	// Reverse the string to get the correct number representation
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
	}
	else
	{
		snprintf(out_buf, MAX_OUTPUT_LENGTH, "Error: Unsupported format specifier");
		return;
	}

	int base = 10;
	bool error = false;
	Int128 value = parse_number(number, &base, &error);
	if (error)
	{
		snprintf(out_buf, MAX_OUTPUT_LENGTH, "Error: Invalid number format");
		return;
	}

	char number_buffer[MAX_OUTPUT_LENGTH] = { 0 };
	bool uppercase = (specifier == 'X');
	switch (specifier)
	{
	case 'd':
		base = 10;
		break;
	case 'x':
	case 'X':
		base = 16;
		break;
	case 'o':
		base = 8;
		break;
	case 'b':
		base = 2;
		break;
	}
	int128_to_string(value, number_buffer, base, uppercase);

	int len = strlen(number_buffer);
	char prefix[3] = { 0 };
	int prefix_len = 0;

	if (alt_form)
	{
		if (specifier == 'x' || specifier == 'X')
		{
			prefix[0] = '0';
			prefix[1] = uppercase ? 'X' : 'x';
			prefix_len = 2;
		}
		else if (specifier == 'o')
		{
			prefix[0] = '0';
			prefix_len = 1;
		}
		else if (specifier == 'b')
		{
			prefix[0] = '0';
			prefix[1] = 'b';
			prefix_len = 2;
		}
	}

	// Handle the sign for decimal output
	char sign = '\0';
	if (specifier == 'd')
	{
		if (value.high == 0 && value.low >= 0)
		{
			if (plus_flag)
			{
				sign = '+';
			}
			else if (space_flag)
			{
				sign = ' ';
			}
		}
	}

	char padded_buffer[MAX_OUTPUT_LENGTH] = { 0 };
	int pad_len = (width > len + prefix_len + (sign ? 1 : 0)) ? (width - len - prefix_len - (sign ? 1 : 0)) : 0;
	int pos = 0;

	if (!left_align)
	{
		for (int i = 0; i < pad_len; i++)
		{
			padded_buffer[pos++] = zero_fill ? '0' : ' ';
		}
	}

	if (sign)
	{
		padded_buffer[pos++] = sign;
	}

	for (int i = 0; i < prefix_len; i++)
	{
		padded_buffer[pos++] = prefix[i];
	}

	for (int i = 0; i < len; i++)
	{
		padded_buffer[pos++] = number_buffer[i];
	}

	if (left_align)
	{
		for (int i = 0; i < pad_len; i++)
		{
			padded_buffer[pos++] = ' ';
		}
	}

	padded_buffer[pos] = '\0';

	strncpy(out_buf, padded_buffer, MAX_OUTPUT_LENGTH);
}
