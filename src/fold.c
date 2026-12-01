#include "util.h"

int main(int argc, char **argv)
{
    uintmax_t width = 80;
    int opt;
    while ((opt = getopt(argc, argv, "bw:")) != -1) {
        if (opt != 'b' && (opt != 'w' || !number(optarg, &width) || !width))
            return usage("fold [-b] [-w width] [file ...]");
    }
    int status = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("fold", path);
            continue;
        }
        uintmax_t column = 0;
        int byte;
        while ((byte = getc(in)) != EOF) {
            if (byte != '\n' && column == width) {
                putchar('\n');
                column = 0;
            }
            putchar(byte);
            column = byte == '\n' ? 0 : column + 1;
        }
        if (close_input(in) < 0)
            status = failure("fold", path);
    }
    return finish_output("fold", status);
}
