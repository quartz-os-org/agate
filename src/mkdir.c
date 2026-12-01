#include "util.h"

int main(int argc, char **argv)
{
    int start = 1;
    if (start < argc && !strcmp(argv[start], "--"))
        ++start;
    if (start == argc)
        return usage("mkdir path ...");
    if (argv[start][0] == '-' && start <= 1)
        return usage("mkdir path ...");
    int status = 0;
    for (int i = start; i < argc; ++i) {
        if (mkdir(argv[i], 0777) < 0)
            status = failure("mkdir", argv[i]);
    }
    return status;
}
