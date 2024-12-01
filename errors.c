#include "errors.h"

#include <stdio.h>

void print_error(error_t error)
{
	switch (error)
	{
	case ERR_INVALID_ARGS:
		fprintf(stderr, "Error: Invalid number of arguments.\n");
		break;
	case ERR_INVALID_FORMAT:
		fprintf(stderr, "Error: Invalid format string.\n");
		break;
	case ERR_INVALID_NUMBER:
		fprintf(stderr, "Error: Invalid number string.\n");
		break;
	default:
		fprintf(stderr, "Error: Unknown error.\n");
		break;
	}
}
