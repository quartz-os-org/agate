#include "util.h"
#include <ctype.h>

static void print_counts(const uintmax_t *counts, const bool *selected, const char *name)
{
    const char *separator = "";
    for (size_t i = 0; i < 3; ++i) {
        if (selected[i]) {
            printf("%s%ju", separator, counts[i]);
            separator = " ";
        }
    }
    if (name)
        printf(" %s", name);
    putchar('\n');
}

int main(int argc, char **argv)
{
    const char *flags = "lwc";
    bool selected[3] = {false};
    bool any = false;
    int opt;
    while ((opt = getopt(argc, argv, "lwc")) != -1) {
        if (opt == '?')
            return usage("wc [-lwc] [file ...]");
        selected[strchr(flags, opt) - flags] = any = true;
    }
    if (!any)
        selected[0] = selected[1] = selected[2] = true;
    uintmax_t total[3] = {0};
    int status = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *name = i == argc ? NULL : argv[i];
        FILE *in = input_file(name ? name : "-");
        if (!in) {
            status = failure("wc", name);
            continue;
        }
        uintmax_t counts[3] = {0};
        bool word = false;
        int byte;
        while ((byte = getc(in)) != EOF) {
            counts[0] += byte == '\n';
            counts[1] += !word && !isspace(byte);
            word = !isspace(byte);
            ++counts[2];
        }
        if (close_input(in) < 0) {
            status = failure("wc", name ? name : "stdin");
            continue;
        }
        print_counts(counts, selected, name);
        for (size_t j = 0; j < 3; ++j)
            total[j] += counts[j];
    }
    if (argc - optind > 1)
        print_counts(total, selected, "total");
    return finish_output("wc", status);
}
