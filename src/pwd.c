#include "common.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("usage: pwd [-P]");
        return finish_output("pwd", 0);
    }
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "-P") != 0)) {
        fputs("usage: pwd [-P]\n", stderr);
        return 2;
    }

    /* Grow the buffer until getcwd can return the whole path. */
    size_t capacity = 256;
    for (;;) {
        char *path = malloc(capacity);
        if (path == NULL) {
            report_error("pwd", "allocate path buffer", errno);
            return 1;
        }
        if (getcwd(path, capacity) != NULL) {
            int status = puts(path) == EOF;
            free(path);
            return finish_output("pwd", status);
        }
        int error = errno;
        free(path);
        if (error != ERANGE || capacity > SIZE_MAX / 2) {
            report_error("pwd", "current directory", error);
            return 1;
        }
        capacity *= 2;
    }
}
