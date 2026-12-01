#include "util.h"
#include <fcntl.h>

static int touch_file(const char *path)
{
    if (utimensat(AT_FDCWD, path, NULL, 0) == 0)
        return 0;
    if (errno != ENOENT)
        return -1;
    int fd = open(path, O_CREAT | O_WRONLY | O_NONBLOCK, 0666);
    if (fd < 0)
        return -1;
    int result = futimens(fd, NULL);
    int error = errno;
    if (close(fd) < 0 && result == 0)
        return -1;
    errno = error;
    return result;
}

int main(int argc, char **argv)
{
    int start = 1;
    if (start < argc && !strcmp(argv[start], "--"))
        ++start;
    if (start == argc)
        return usage("touch path ...");
    if (argv[start][0] == '-' && start <= 1)
        return usage("touch path ...");
    int status = 0;
    for (int i = start; i < argc; ++i) {
        if (touch_file(argv[i]) < 0)
            status = failure("touch", argv[i]);
    }
    return status;
}
