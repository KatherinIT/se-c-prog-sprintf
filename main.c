#include "errors.h"
#include "print.h"

#include <stdio.h>

int main(int argc, char *argv[])
{
	if (argc != 3)
	{
		print_error(ERR_INVALID_ARGS);
		return 1;
	}

	const char *format = argv[1];
	const char *number = argv[2];
	char output[256] = { 0 };

	if (!is_valid_format(format))
	{
		print_error(ERR_INVALID_FORMAT);
		return 1;
	}

	if (!is_valid_number(number))
	{
		print_error(ERR_INVALID_NUMBER);
		return 1;
	}

	// Parse the number
	int128_t value = parse_number(number);

	// Check if the result is invalid (error marker in result.bytes[0])
	if (value.bytes[0] == 0xFF)
	{
		return 1;	 // Invalid number encountered
	}

	print(output, format, number);

	puts(output);
	return 0;
}
