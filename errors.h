#ifndef ERRORS_H
#define ERRORS_H

typedef enum
{
	ERR_INVALID_ARGS,
	ERR_INVALID_FORMAT,
	ERR_INVALID_NUMBER
} error_t;

void print_error(error_t error);

#endif
