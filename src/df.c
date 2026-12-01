#include "util.h"
#include <sys/statvfs.h>

int main(int argc, char **argv)
{
    puts("Path  1K-blocks  Used  Available");
    int status = 0;
    for (int i = 1; i < argc || i == 1; ++i) {
        const char *path = argc == 1 ? "." : argv[i];
        struct statvfs info;
        if (statvfs(path, &info) < 0) {
            status = failure("df", path);
            continue;
        }
        long double unit = (long double)info.f_frsize / 1024;
        printf("%s  %.0Lf  %.0Lf  %.0Lf\n", path, info.f_blocks * unit,
               (info.f_blocks - info.f_bfree) * unit, info.f_bavail * unit);
    }
    return finish_output("df", status);
}
