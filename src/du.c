#include "walk.h"

static int accumulate(const char *path, const struct stat *info, size_t depth,
                      bool after, void *data)
{
    (void)depth;
    uintmax_t *blocks = data;
    if (!after) {
        if ((uintmax_t)info->st_blocks > UINTMAX_MAX - *blocks) {
            errno = EOVERFLOW;
            return failure("du", path);
        }
        *blocks += (uintmax_t)info->st_blocks;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int start = argc > 1 && !strcmp(argv[1], "-s") ? 2 : 1;
    int status = 0;
    for (int i = start; i < argc || i == start; ++i) {
        const char *path = i == argc ? "." : argv[i];
        uintmax_t blocks = 0;
        status |= walk("du", path, 0, true, accumulate, &blocks);
        printf("%ju\t%s\n", blocks / 2 + blocks % 2, path);
    }
    return finish_output("du", status);
}
