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

	char *format = argv[1];
	char *number = argv[2];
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

	print(output, format, number);

	puts(output);
	return 0;
}
