#include "lines.h"

static void emit(const struct line *line, size_t count, bool counts, bool duplicates)
{
    if (!count || (duplicates && count < 2))
        return;
    if (counts)
        printf("%7zu ", count);
    write_line(line);
}

int main(int argc, char **argv)
{
    bool counts = false;
    bool duplicates = false;
    int opt;
    while ((opt = getopt(argc, argv, "cd")) != -1) {
        if (opt == 'c')
            counts = true;
        else if (opt == 'd')
            duplicates = true;
        else
            return usage("uniq [-cd] [input]");
    }
    if (argc - optind > 1)
        return usage("uniq [-cd] [input]");
    const char *path = optind == argc ? "-" : argv[optind];
    FILE *in = input_file(path);
    if (!in)
        return failure("uniq", path);

    struct line previous = {0};
    char *data = NULL;
    size_t capacity = 0;
    size_t count = 0;
    ssize_t length;
    while ((length = getline(&data, &capacity, in)) >= 0) {
        if (length && data[length - 1] == '\n')
            --length;
        struct line next = {.data = data, .size = (size_t)length};
        if (count && !compare_line(&previous, &next)) {
            ++count;
            continue;
        }
        emit(&previous, count, counts, duplicates);
        free(previous.data);
        previous = next;
        data = NULL;
        capacity = 0;
        count = 1;
    }
    int status = !feof(in) ? failure("uniq", path) : 0;
    if (close_input(in) < 0 && !status)
        status = failure("uniq", path);
    if (!status)
        emit(&previous, count, counts, duplicates);
    free(previous.data);
    free(data);
    return finish_output("uniq", status);
}
