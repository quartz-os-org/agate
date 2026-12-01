#include "lines.h"

static int tail(FILE *in, size_t count)
{
    if (!count)
        return 0;
    struct line *ring = calloc(count, sizeof *ring);
    if (!ring)
        return -1;
    size_t position = 0;
    size_t filled = 0;
    char *data = NULL;
    size_t capacity = 0;
    ssize_t length;
    /* Retain only the requested suffix, including any missing final newline. */
    while ((length = getline(&data, &capacity, in)) >= 0) {
        free(ring[position].data);
        ring[position] = (struct line){.data = data, .size = (size_t)length};
        position = (position + 1) % count;
        if (filled < count)
            ++filled;
        data = NULL;
        capacity = 0;
    }
    int result = feof(in) && !ferror(in) ? 0 : -1;
    for (size_t i = 0; i < filled; ++i) {
        size_t index = filled == count ? (position + i) % count : i;
        if (!result && fwrite(ring[index].data, 1, ring[index].size, stdout)
                       != ring[index].size)
            result = -1;
        free(ring[index].data);
    }
    free(data);
    free(ring);
    return result;
}

int main(int argc, char **argv)
{
    uintmax_t count = 10;
    int arg = 1;
    if (argc >= 3 && !strcmp(argv[1], "-n")) {
        if (!number(argv[2], &count) || count > SIZE_MAX / sizeof(struct line))
            return usage("tail [-n lines] [file ...]");
        arg = 3;
    }
    int status = 0;
    for (int i = arg; i < argc || i == arg; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("tail", path);
            continue;
        }
        if (argc - arg > 1)
            printf("%s==> %s <==\n", i == arg ? "" : "\n", path);
        if (tail(in, (size_t)count) < 0)
            status = failure("tail", path);
        if (close_input(in) < 0)
            status = failure("tail", path);
    }
    return finish_output("tail", status);
}
