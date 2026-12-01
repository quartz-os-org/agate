#include "paths.h"

int main(int argc, char **argv)
{
    if (argc != 3)
        return usage("mv source destination");
    char *target = destination(argv[1], argv[2]);
    if (!target)
        return failure("mv", argv[2]);
    int status = rename(argv[1], target) < 0 ? failure("mv", target) : 0;
    free(target);
    return status;
}
