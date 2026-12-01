#include "util.h"
#include <ctype.h>

static int paragraph(FILE *in, uintmax_t width)
{
    char *line = NULL;
    size_t capacity = 0;
    uintmax_t column = 0;
    ssize_t length;
    while ((length = getline(&line, &capacity, in)) >= 0) {
        size_t i = 0;
        bool blank = true;
        while (i < (size_t)length) {
            if (isspace((unsigned char)line[i])) {
                ++i;
                continue;
            }
            size_t start = i;
            while (i < (size_t)length && !isspace((unsigned char)line[i]))
                ++i;
            size_t word = i - start;
            blank = false;
            if (column && (column >= width || word >= width - column)) {
                putchar('\n');
                column = 0;
            }
            if (column) {
                putchar(' ');
                ++column;
            }
            fwrite(line + start, 1, word, stdout);
            column += word;
        }
        if (blank) {
            if (column)
                putchar('\n');
            putchar('\n');
            column = 0;
        }
    }
    if (column)
        putchar('\n');
    free(line);
    return feof(in) ? 0 : -1;
}

int main(int argc, char **argv)
{
    uintmax_t width = 75;
    int opt;
    while ((opt = getopt(argc, argv, "w:")) != -1)
        if (opt != 'w' || !number(optarg, &width) || !width)
            return usage("fmt [-w width] [file ...]");
    int status = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("fmt", path);
            continue;
        }
        int result = paragraph(in, width);
        if (close_input(in) < 0 || result < 0)
            status = failure("fmt", path);
    }
    return finish_output("fmt", status);
}
