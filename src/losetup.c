#include "storage.h"
#include <linux/loop.h>

static int attach(const char *path, int backing, bool readonly)
{
    /* LOOP_CONFIGURE binds the file and applies flags in one operation. */
    int loop = open(path, O_RDWR | O_CLOEXEC);
    if (loop < 0)
        return -1;
    struct loop_config config = {0};
    config.fd = (uint32_t)backing;
    config.info.lo_flags = readonly ? LO_FLAGS_READ_ONLY : 0;
    int result = ioctl(loop, LOOP_CONFIGURE, &config);
    int error = errno;
    close(loop);
    errno = error;
    return result;
}

static int find_or_attach(const char *file, bool readonly)
{
    int control = open("/dev/loop-control", O_RDWR | O_CLOEXEC);
    if (control < 0)
        return failure("losetup", "/dev/loop-control");
    int backing = -1;
    int status = 1;
    if (file) {
        backing = open(file, (readonly ? O_RDONLY : O_RDWR) | O_CLOEXEC | O_NONBLOCK);
        if (backing < 0) {
            status = failure("losetup", file);
            goto done;
        }
        struct stat info;
        if (fstat(backing, &info) < 0) {
            status = failure("losetup", file);
            goto done;
        }
        if (!S_ISREG(info.st_mode) && !S_ISBLK(info.st_mode)) {
            errno = EINVAL;
            status = failure("losetup", file);
            goto done;
        }
    }

    /* Another process can claim a free device before LOOP_CONFIGURE. */
    for (unsigned attempt = 0; attempt < 16; ++attempt) {
        int number = ioctl(control, LOOP_CTL_GET_FREE);
        if (number < 0) {
            status = failure("losetup", "/dev/loop-control");
            goto done;
        }
        char path[32];
        snprintf(path, sizeof path, "/dev/loop%d", number);
        if (!file || attach(path, backing, readonly) == 0) {
            puts(path);
            status = finish_output("losetup", 0);
            goto done;
        }
        if (errno != EBUSY) {
            status = failure("losetup", path);
            goto done;
        }
    }
    errno = EBUSY;
    status = failure("losetup", "select a free loop device");
done:
    if (backing >= 0)
        close(backing);
    close(control);
    return status;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "-d")) {
        int fd = open(argv[2], O_RDWR | O_CLOEXEC | O_NONBLOCK);
        if (fd < 0)
            return failure("losetup", argv[2]);
        int status = ioctl(fd, LOOP_CLR_FD, 0) < 0 ? failure("losetup", argv[2]) : 0;
        close(fd);
        return status;
    }
    if (argc >= 2 && !strcmp(argv[1], "-f")) {
        if (argc == 2)
            return find_or_attach(NULL, false);
        if (argc == 3 && argv[2][0] != '-')
            return find_or_attach(argv[2], false);
        if (argc == 4 && !strcmp(argv[2], "-r"))
            return find_or_attach(argv[3], true);
    }
    return usage("losetup -f [-r] [FILE] | losetup -d DEVICE");
}
