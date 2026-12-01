#include "util.h"
#include <sys/mount.h>

int main(int argc, char **argv)
{
    int flags = 0;
    int option = getopt(argc, argv, "l");
    if (option == 'l')
        flags = MNT_DETACH;
    if ((option != -1 && option != 'l') || argc - optind != 1)
        return usage("umount [-l] TARGET");
    return umount2(argv[optind], flags) < 0 ? failure("umount", argv[optind]) : 0;
}
