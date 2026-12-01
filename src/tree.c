#include "walk.h"

static int show(const char *path, const struct stat *info, size_t depth,
                bool after, void *data)
{
    (void)info;
    (void)data;
    if (after)
        return 0;
    const char *name = depth ? strrchr(path, '/') + 1 : path;
    for (size_t i = 0; i < depth; ++i)
        fputs("    ", stdout);
    return print_path(name) < 0 || putchar('\n') == EOF;
}

int main(int argc, char **argv)
{
    bool hidden = argc > 1 && !strcmp(argv[1], "-a");
    int start = hidden ? 2 : 1;
    if (argc > start + 1)
        return usage("tree [-a] [path]");
    int status = walk("tree", argc == start ? "." : argv[start], 0, hidden, show, NULL);
    return finish_output("tree", status);
}
