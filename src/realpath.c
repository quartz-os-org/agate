#include "util.h"

int main(int argc, char **argv)
{
    if (argc != 2)
        return usage("realpath path");
    char *path = realpath(argv[1], NULL);
    if (!path)
        return failure("realpath", argv[1]);
    puts(path);
    free(path);
    return finish_output("realpath", 0);
}
