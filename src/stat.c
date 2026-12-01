#include "common.h"

#include <errno.h>
#include <inttypes.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *file_type(mode_t mode)
{
    if (S_ISREG(mode)) return "regular file";
    if (S_ISDIR(mode)) return "directory";
    if (S_ISLNK(mode)) return "symbolic link";
    if (S_ISCHR(mode)) return "character device";
    if (S_ISBLK(mode)) return "block device";
    if (S_ISFIFO(mode)) return "fifo";
    if (S_ISSOCK(mode)) return "socket";
    return "unknown";
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        puts("usage: stat [-L] [--] path ...");
        return finish_output("stat", 0);
    }

    int follow = 0;
    int option;
    opterr = 0;
    while ((option = getopt(argc, argv, "+L")) != -1) {
        if (option != 'L') {
            fputs("usage: stat [-L] [--] path ...\n", stderr);
            return 2;
        }
        follow = 1;
    }
    if (optind == argc) {
        fputs("usage: stat [-L] [--] path ...\n", stderr);
        return 2;
    }

    int status = 0;
    for (int index = optind; index < argc; ++index) {
        const char *path = argv[index];
        struct stat info;
        int result = follow ? stat(path, &info) : lstat(path, &info);
        if (result < 0) {
            report_error("stat", path, errno);
            status = 1;
            continue;
        }
        if (fputs("path: ", stdout) == EOF || print_path(path) < 0)
            return 1;
        if (printf("\ntype: %s\nsize: %jd\nmode: %04jo\n"
                   "uid: %ju\ngid: %ju\ninode: %ju\nlinks: %ju\n",
                   file_type(info.st_mode), (intmax_t)info.st_size,
                   (uintmax_t)(info.st_mode & 07777), (uintmax_t)info.st_uid,
                   (uintmax_t)info.st_gid, (uintmax_t)info.st_ino,
                   (uintmax_t)info.st_nlink) < 0)
            return 1;
    }
    return finish_output("stat", status);
}
