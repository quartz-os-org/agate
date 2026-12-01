#include "common.h"

#include <errno.h>

static int copy_stream(FILE *input, const char *name)
{
    unsigned char buffer[16384];
    size_t length;

    while ((length = fread(buffer, 1, sizeof buffer, input)) > 0) {
        if (fwrite(buffer, 1, length, stdout) != length) {
            report_error("cat", "standard output", errno);
            return 2;
        }
    }
    if (ferror(input)) {
        report_error("cat", name, errno);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        puts("usage: cat [--] [file ...]");
        return finish_output("cat", 0);
    }

    int first = argc > 1 && strcmp(argv[1], "--") == 0 ? 2 : 1;
    if (first == argc) {
        return finish_output("cat", copy_stream(stdin, "standard input") != 0);
    }

    int status = 0;
    for (int index = first; index < argc; ++index) {
        const char *name = argv[index];
        FILE *input = strcmp(name, "-") == 0 ? stdin : fopen(name, "rb");
        if (input == NULL) {
            report_error("cat", name, errno);
            status = 1;
            continue;
        }

        int result = copy_stream(input, name);
        if (input != stdin && fclose(input) == EOF) {
            report_error("cat", name, errno);
            status = 1;
        }
        if (result == 2)
            return 1;
        if (result != 0)
            status = 1;
    }
    return finish_output("cat", status);
}
