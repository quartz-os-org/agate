#include "storage.h"

static void print_uuid(const unsigned char *bytes)
{
    fputs(" UUID=", stdout);
    for (unsigned i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10)
            putchar('-');
        printf("%02x", bytes[i]);
    }
}

static int identify(int fd, const char *path)
{
    struct storage_signature signature;
    int result = storage_probe(fd, &signature);
    if (result < 0)
        return failure("blkid", path);
    if (!result)
        return 1;

    printf("%s: TYPE=%s", path, signature.type);
    if (signature.has_uuid)
        print_uuid(signature.uuid);
    putchar('\n');
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2 || argv[1][0] == '-')
        return usage("blkid DEVICE...");
    int status = 0;
    for (int i = 1; i < argc; ++i) {
        int fd = open(argv[i], O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (fd < 0) {
            status = failure("blkid", argv[i]);
            continue;
        }
        struct stat info;
        if (fstat(fd, &info) < 0) {
            status = failure("blkid", argv[i]);
        } else if (!S_ISREG(info.st_mode) && !S_ISBLK(info.st_mode)) {
            errno = ENOTBLK;
            status = failure("blkid", argv[i]);
        } else if (identify(fd, argv[i])) {
            status = 1;
        }
        close(fd);
    }
    return finish_output("blkid", status);
}
