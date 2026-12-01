#include "lines.h"

int main(int argc, char **argv)
{
    bool hide[3] = {false};
    int opt;
    while ((opt = getopt(argc, argv, "123")) != -1) {
        if (opt == '?')
            return usage("comm [-123] sorted-file sorted-file");
        hide[opt - '1'] = true;
    }
    if (argc - optind != 2)
        return usage("comm [-123] sorted-file sorted-file");
    struct lines a = {0};
    struct lines b = {0};
    int status = load_lines("comm", argv[optind], &a);
    status |= load_lines("comm", argv[optind + 1], &b);
    size_t i = 0;
    size_t j = 0;
    while (!status && (i < a.count || j < b.count)) {
        int order = i == a.count ? 1 : j == b.count ? -1
                                          : compare_line(&a.items[i], &b.items[j]);
        int column = order < 0 ? 0 : order > 0 ? 1 : 2;
        struct line *item = order <= 0 ? &a.items[i++] : &b.items[j];
        j += order >= 0;
        if (hide[column])
            continue;
        for (int c = 0; c < column; ++c)
            if (!hide[c])
                putchar('\t');
        write_line(item);
    }
    free_lines(&a);
    free_lines(&b);
    return finish_output("comm", status);
}
