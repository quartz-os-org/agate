#include "util.h"

int main(int argc, char **argv)
{
    if (argc != 2)
        return usage("readlink link");
    for (size_t size = 256; size <= SIZE_MAX / 2; size *= 2) {
        char *target = malloc(size);
        if (!target)
            return failure("readlink", argv[1]);
        ssize_t length = readlink(argv[1], target, size);
        if (length < 0) {
            int error = errno;
            free(target);
            report_error("readlink", argv[1], error);
            return 1;
        }
        if ((size_t)length < size) {
            fwrite(target, 1, (size_t)length, stdout);
            putchar('\n');
            free(target);
            return finish_output("readlink", 0);
        }
        free(target);
    }
    return 1;
}
