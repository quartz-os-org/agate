#include "util.h"
#include <fcntl.h>

int main(int argc, char **argv)
{
    uintmax_t size;
    if (argc < 4 || strcmp(argv[1], "-s") || !number(argv[2], &size) ||
        size > INT64_MAX)
        return usage("truncate -s bytes file ...");
    int status = 0;
    for (int i = 3; i < argc; ++i) {
        int fd = open(argv[i], O_WRONLY | O_CREAT | O_NONBLOCK, 0666);
        if (fd < 0) {
            status = failure("truncate", argv[i]);
            continue;
        }
        if (ftruncate(fd, (off_t)size) < 0)
            status = failure("truncate", argv[i]);
        if (close(fd) < 0)
            status = failure("truncate", argv[i]);
    }
    return status;
}
