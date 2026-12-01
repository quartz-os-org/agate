#include "copy.h"

int main(int argc, char **argv)
{
    mode_t mode = 0755;
    int start = 1;
    if (argc >= 3 && !strcmp(argv[1], "-m")) {
        if (!mode_number(argv[2], &mode))
            return usage("install [-m octal-mode] source destination");
        start = 3;
    }
    if (argc != start + 2)
        return usage("install [-m octal-mode] source destination");
    return copy_file("install", argv[start], argv[start + 1], true, mode);
}
