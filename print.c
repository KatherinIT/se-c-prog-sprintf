#include "print.h"

#include "format.h"
#include "number_conversion.h"

#include <stdio.h>
#include <string.h>

void print(char *out_buf, const char *format, const char *number)
{
	int128_t value;

	if (!parse_number(number, &value))
	{
		snprintf(out_buf, 256, "Error: invalid number format.\n");
		return;
	}

	if (!format_string(out_buf, 256, format, value))
	{
		snprintf(out_buf, 256, "Error: invalid format string.\n");
		return;
	}
}
