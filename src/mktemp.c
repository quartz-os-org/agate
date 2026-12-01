#include "util.h"

int main(int argc, char **argv)
{
    bool directory = argc > 1 && !strcmp(argv[1], "-d");
    int start = directory ? 2 : 1;
    if (argc > start + 1)
        return usage("mktemp [-d] [template]");
    char *path = strdup(argc == start ? "/tmp/agate.XXXXXXXX" : argv[start]);
    if (!path)
        return failure("mktemp", "template");

    int status = 0;
    if (directory) {
        if (!mkdtemp(path))
            status = failure("mktemp", path);
    } else {
        int fd = mkstemp(path);
        if (fd < 0 || close(fd) < 0)
            status = failure("mktemp", path);
    }
    if (!status)
        puts(path);
    free(path);
    return finish_output("mktemp", status);
}
