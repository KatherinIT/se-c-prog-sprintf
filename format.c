#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "print.h"

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <format> <number>\n", argv[0]);
        return 1;
    }

    char out_buf[256];
    if (!strchr(argv[1], '%')) {
        fprintf(stderr, "Error: format string must contain '%%'.\n");
        return 1;
    }

    print(out_buf, argv[1], argv[2]);

    puts(out_buf);
    return 0;
}
