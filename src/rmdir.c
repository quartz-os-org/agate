#include "util.h"

int main(int argc, char **argv)
{
    int start = 1;
    if (start < argc && !strcmp(argv[start], "--"))
        ++start;
    if (start == argc)
        return usage("rmdir path ...");
    if (argv[start][0] == '-' && start <= 1)
        return usage("rmdir path ...");
    int status = 0;
    for (int i = start; i < argc; ++i) {
        if (rmdir(argv[i]) < 0)
            status = failure("rmdir", argv[i]);
    }
    return status;
}
