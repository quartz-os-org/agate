#include "lines.h"

int main(int argc, char **argv)
{
    bool reverse = false;
    bool unique = false;
    int opt;
    while ((opt = getopt(argc, argv, "ru")) != -1) {
        if (opt == 'r')
            reverse = true;
        else if (opt == 'u')
            unique = true;
        else
            return usage("sort [-ru] [file ...]");
    }
    struct lines lines = {0};
    int status = 0;
    for (int i = optind; i < argc || i == optind; ++i)
        status |= load_lines("sort", i == argc ? "-" : argv[i], &lines);
    if (!status && lines.count) {
        qsort(lines.items, lines.count, sizeof *lines.items, compare_line);
        struct line *previous = NULL;
        for (size_t i = 0; i < lines.count; ++i) {
            struct line *line = &lines.items[reverse ? lines.count - 1 - i : i];
            if (!unique || !previous || compare_line(previous, line))
                write_line(line);
            previous = line;
        }
    }
    free_lines(&lines);
    return finish_output("sort", status);
}
