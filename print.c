#include "print.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX_OUT_LEN 255

// Структура для представления 128-битного числа
typedef struct
{
	long long high;	   // Старшая часть числа
	long long low;	   // Младшая часть числа
} int128;

// Функция для разбора строки в 128-битное число
int128 parse_number(const char *number, int *error)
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

	int128 value = { 0, 0 };	// Инициализация старшей и младшей части числа
	while (*number)
	{
		if (isdigit(*number))
		{
			value.low = value.low * base + (*number - '0');
		}
		else if (isalpha(*number))
		{
			value.low = value.low * base + (tolower(*number) - 'a' + 10);
		}
		else
		{
			*error = 1;
			return value;
		}
		number++;
	}

	// Преобразование в отрицательное число
	if (is_negative)
	{
		value.high = -value.high;
		value.low = -value.low;
	}

	return value;
}

// Функция для преобразования 128-битного числа в строку
void int128_to_str(int128 num, char *buffer, int base, int uppercase)
{
	const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
	char temp[130];
	int i = 0;

	// Обработка знака для десятичных чисел
	if (num.high < 0)
	{
		num.high = -num.high;
		num.low = -num.low;
		temp[i++] = '-';
	}

	// Преобразование старшей части числа
	do
	{
		temp[i++] = digits[num.high % base];
		num.high /= base;
	} while (num.high > 0);

	// Преобразование младшей части числа
	do
	{
		temp[i++] = digits[num.low % base];
		num.low /= base;
	} while (num.low > 0);

	temp[i] = '\0';

	// Перевернуть строку
	int j = 0;
	while (i > 0)
	{
		buffer[j++] = temp[--i];
	}
	buffer[j] = '\0';
}

// Функция для печати 128-битного числа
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

	while (*p)
	{
		if (*p == '-')
			align_left = 1;
		else if (*p == '+')
			show_sign = 1;
		else if (*p == ' ')
			space_sign = 1;
		else if (*p == '0')
			zero_pad = 1;
		else if (*p == '#')
			alt_form = 1;
		else
			break;
		p++;
	}

	while (isdigit(*p))
	{
		width = width * 10 + (*p - '0');
		p++;
	}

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

	int error = 0;
	int128 value = parse_number(number, &error);
	if (error)
	{
		fprintf(stderr, "Error: Invalid number\n");
		return;
	}

	int128_to_str(value, temp, base, uppercase);

	// Handling alternative format (prefixes for binary, octal, hexadecimal)
	if (alt_form)
	{
		if (base == 2)
			strcpy(prefix, "0b");	 // binary prefix
		else if (base == 8)
			strcpy(prefix, "0");	// octal prefix
		else if (base == 16)
			strcpy(prefix, uppercase ? "0X" : "0x");	// hex prefix
	}

	// Handling the sign
	char sign = 0;
	if (value.high >= 0)
	{
		if (show_sign)
			sign = '+';
		else if (space_sign)
			sign = ' ';
	}

	int len = strlen(temp) + strlen(prefix) + (sign ? 1 : 0);
	int padding = (width > len) ? width - len : 0;

	char *res_ptr = out_buf;

	// Padding before the number
	if (!align_left)
	{
		char pad_char = zero_pad ? '0' : ' ';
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
		res_ptr += strlen(prefix);
	}

	// Copying the number
	strcpy(res_ptr, temp);
	res_ptr += strlen(temp);

	// Padding after the number
	if (align_left)
	{
		for (int i = 0; i < padding; i++)
		{
			*res_ptr++ = ' ';
		}
	}

	*res_ptr = '\0';
}
