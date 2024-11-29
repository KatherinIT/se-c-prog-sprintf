#include "print.h"

#include <stdio.h>
#include <stdlib.h>

#define MAX_OUTPUT_LENGTH 255

int main(int argc, char *argv[])
{
	if (argc != 3)
	{
		printf("Usage: %s <format> <number>\n", argv[0]);
		return 1;
	}

	char out_buf[MAX_OUTPUT_LENGTH];
	print(out_buf, argv[1], argv[2]);
	puts(out_buf);

	return 0;
}
