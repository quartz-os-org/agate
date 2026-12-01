#include "util.h"
#include <libgen.h>

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3)
        return usage("basename path [suffix]");
    char *name = basename(argv[1]);
    if (argc == 3) {
        size_t length = strlen(name);
        size_t suffix = strlen(argv[2]);
        if (suffix < length && !strcmp(name + length - suffix, argv[2]))
            name[length - suffix] = '\0';
    }
    puts(name);
    return finish_output("basename", 0);
}
