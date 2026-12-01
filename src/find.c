#include "walk.h"
#include <fnmatch.h>

static int show(const char *path, const struct stat *info, size_t depth,
                bool after, void *data)
{
    (void)info;
    (void)depth;
    const char *pattern = data;
    if (after)
        return 0;
    size_t length = strlen(path);
    while (length > 1 && path[length - 1] == '/')
        --length;
    size_t start = length;
    while (start && path[start - 1] != '/')
        --start;
    if (pattern) {
        char *name = strndup(path + start, length - start);
        if (!name)
            return failure("find", path);
        bool match = fnmatch(pattern, name, 0) == 0;
        free(name);
        if (!match)
            return 0;
    }
    return puts(path) == EOF;
}

int main(int argc, char **argv)
{
    int arg = 1;
    const char *path = ".";
    const char *pattern = NULL;
    if (arg < argc && argv[arg][0] != '-')
        path = argv[arg++];
    if (argc - arg >= 2 && !strcmp(argv[arg], "-name")) {
        pattern = argv[arg + 1];
        arg += 2;
    }
    if (arg < argc && !strcmp(argv[arg], "-print"))
        ++arg;
    if (arg != argc)
        return usage("find [path] [-name pattern] [-print]");
    return finish_output("find", walk("find", path, 0, true, show, (void *)pattern));
}
