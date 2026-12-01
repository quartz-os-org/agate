#include "util.h"

extern char **environ;

int main(int argc, char **argv)
{
    int arg = 1;
    if (arg < argc && !strcmp(argv[arg], "-i")) {
        static char *empty[] = {NULL};
        environ = empty;
        ++arg;
    }
    if (arg < argc && !strcmp(argv[arg], "--"))
        ++arg;
    while (arg < argc) {
        char *equal = strchr(argv[arg], '=');
        if (!equal)
            break;
        *equal = '\0';
        if (setenv(argv[arg], equal + 1, 1) < 0)
            return failure("env", argv[arg]);
        ++arg;
    }
    if (arg < argc) {
        execvp(argv[arg], argv + arg);
        int status = errno == ENOENT ? 127 : 126;
        failure("env", argv[arg]);
        return status;
    }
    for (char **item = environ; *item; ++item)
        puts(*item);
    return finish_output("env", 0);
}
