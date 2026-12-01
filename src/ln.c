#include "paths.h"

int main(int argc, char **argv)
{
    bool symbolic = argc > 1 && !strcmp(argv[1], "-s");
    int start = symbolic ? 2 : 1;
    if (argc != start + 2)
        return usage("ln [-s] source destination");
    char *target = destination(argv[start], argv[start + 1]);
    if (!target)
        return failure("ln", argv[start + 1]);
    int result = symbolic ? symlink(argv[start], target) : link(argv[start], target);
    int status = result < 0 ? failure("ln", target) : 0;
    free(target);
    return status;
}
