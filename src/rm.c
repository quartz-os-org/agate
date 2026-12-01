#include "util.h"

int main(int argc, char **argv)
{
    int start = 1;
    bool force = argc > 1 && !strcmp(argv[1], "-f");
    if (force)
        ++start;
    bool end_options = start < argc && !strcmp(argv[start], "--");
    if (end_options)
        ++start;
    if (start == argc)
        return force ? 0 : usage("rm [-f] path ...");
    if (!end_options) {
        for (int i = start; i < argc; ++i)
            if (argv[i][0] == '-' && argv[i][1])
                return usage("rm [-f] [--] path ...");
    }
    int status = 0;
    for (int i = start; i < argc; ++i) {
        if (unlink(argv[i]) < 0 && !(force && errno == ENOENT))
            status = failure("rm", argv[i]);
    }
    return status;
}
