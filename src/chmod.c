#include "util.h"

int main(int argc, char **argv)
{
    mode_t mode;
    if (argc < 3 || !mode_number(argv[1], &mode))
        return usage("chmod octal-mode path ...");
    int status = 0;
    for (int i = 2; i < argc; ++i)
        if (chmod(argv[i], mode) < 0)
            status = failure("chmod", argv[i]);
    return status;
}
