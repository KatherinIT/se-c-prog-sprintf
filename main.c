#include "print.h"

#include <stdio.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <format> <number>\n", argv[0]);
        return 1;
    }

    const char *format = argv[1];
    const char *number = argv[2];
    char out_buf[256] = {0};

    print(out_buf, format, number);

    if (out_buf[0] == '\0') {
        fprintf(stderr, "Error occurred during formatting.\n");
        return 1;
    }
    puts(out_buf);

    return 0;
}
