#ifndef AGATE_COPY_H
#define AGATE_COPY_H

#include "paths.h"
#include <fcntl.h>

static inline int copy_file(const char *cmd, const char *source,
                            const char *name, bool set_mode, mode_t mode)
{
    char *target = destination(source, name);
    if (!target)
        return failure(cmd, name);

    int status = 0;
    int source_fd = open(source, O_RDONLY | O_NONBLOCK);
    FILE *in = NULL;
    FILE *out = NULL;
    int target_fd = -1;
    struct stat from;
    struct stat to;

    if (source_fd < 0 || fstat(source_fd, &from) < 0) {
        status = failure(cmd, source);
        goto done;
    }
    if (!S_ISREG(from.st_mode)) {
        fprintf(stderr, "%s: %s: expected a regular file\n", cmd, source);
        status = 1;
        goto done;
    }

    /* Compare opened descriptors before truncation, including hard links. */
    target_fd = open(target, O_WRONLY | O_CREAT | O_NONBLOCK,
                     set_mode ? 0600 : from.st_mode & 0777);
    if (target_fd < 0 || fstat(target_fd, &to) < 0) {
        status = failure(cmd, target);
        goto done;
    }
    if (!S_ISREG(to.st_mode) ||
        (from.st_dev == to.st_dev && from.st_ino == to.st_ino)) {
        fprintf(stderr, "%s: %s: destination is not a different regular file\n",
                cmd, target);
        status = 1;
        goto done;
    }
    in = fdopen(source_fd, "rb");
    out = fdopen(target_fd, "wb");
    if (!in || !out || ftruncate(target_fd, 0) < 0 ||
        copy_stream(in, out) < 0 || fflush(out) == EOF ||
        (set_mode && fchmod(target_fd, mode) < 0))
        status = failure(cmd, target);

done:
    if ((in ? fclose(in) : source_fd >= 0 ? close(source_fd) : 0) < 0)
        status = failure(cmd, source);
    if ((out ? fclose(out) : target_fd >= 0 ? close(target_fd) : 0) < 0)
        status = failure(cmd, target);
    free(target);
    return status;
}

#endif
