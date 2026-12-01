#include "util.h"

static bool selected(const char *list, uintmax_t index, bool *valid)
{
    bool match = false;
    while (*list) {
        char *end;
        errno = 0;
        uintmax_t first = strtoumax(list, &end, 10);
        if (errno || (*list != '-' && (*list < '1' || *list > '9')))
            break;
        if (end == list || *list == '-') {
            first = 1;
            end = (char *)list;
        }
        uintmax_t last = first;
        if (*end == '-') {
            ++end;
            if (*end >= '0' && *end <= '9')
                last = strtoumax(end, &end, 10);
            else
                last = UINTMAX_MAX;
        }
        if (errno || last < first || (*end && *end != ','))
            break;
        match |= index >= first && index <= last;
        if (!*end) {
            *valid = true;
            return match;
        }
        list = end + 1;
    }
    *valid = false;
    return false;
}

int main(int argc, char **argv)
{
    const char *list = NULL;
    bool fields = false;
    int delimiter = '\t';
    int opt;
    while ((opt = getopt(argc, argv, "b:c:f:d:")) != -1) {
        if (opt == 'd' && strlen(optarg) == 1)
            delimiter = (unsigned char)*optarg;
        else if ((opt == 'b' || opt == 'c' || opt == 'f') && !list) {
            fields = opt == 'f';
            list = optarg;
        } else
            return usage("cut {-b list|-c list|-f list [-d delimiter]} [file ...]");
    }
    bool valid = false;
    if (list)
        selected(list, 1, &valid);
    if (!valid)
        return usage("cut {-b list|-c list|-f list [-d delimiter]} [file ...]");

    int status = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("cut", path);
            continue;
        }
        char *line = NULL;
        size_t capacity = 0;
        ssize_t length;
        while ((length = getline(&line, &capacity, in)) >= 0) {
            size_t size = (size_t)length;
            if (size && line[size - 1] == '\n')
                --size;
            if (!fields) {
                for (size_t j = 0; j < size; ++j)
                    if (selected(list, j + 1, &valid))
                        putchar((unsigned char)line[j]);
            } else if (!memchr(line, delimiter, size)) {
                fwrite(line, 1, size, stdout);
            } else {
                size_t start = 0;
                uintmax_t field = 1;
                bool emitted = false;
                for (size_t j = 0; j <= size; ++j) {
                    if (j != size && (unsigned char)line[j] != delimiter)
                        continue;
                    if (selected(list, field, &valid)) {
                        if (emitted)
                            putchar(delimiter);
                        fwrite(line + start, 1, j - start, stdout);
                        emitted = true;
                    }
                    ++field;
                    start = j + 1;
                }
            }
            putchar('\n');
        }
        free(line);
        bool failed = !feof(in);
        if (close_input(in) < 0 || failed)
            status = failure("cut", path);
    }
    return finish_output("cut", status);
}
