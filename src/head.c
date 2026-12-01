#include "util.h"

int main(int argc, char **argv)
{
    uintmax_t count = 10;
    int arg = 1;
    if (argc >= 3 && !strcmp(argv[1], "-n")) {
        if (!number(argv[2], &count))
            return usage("head [-n lines] [file ...]");
        arg = 3;
    }
    int status = 0;
    for (int i = arg; i < argc || i == arg; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("head", path);
            continue;
        }
        if (argc - arg > 1)
            printf("%s==> %s <==\n", i == arg ? "" : "\n", path);
        uintmax_t left = count;
        int byte;
        while (left && (byte = getc(in)) != EOF) {
            if (putchar(byte) == EOF) {
                close_input(in);
                return failure("head", "stdout");
            }
            if (byte == '\n')
                --left;
        }
        if (close_input(in) < 0)
            status = failure("head", path);
    }
    return finish_output("head", status);
}
