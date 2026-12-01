#include "owner.h"

int main(int argc, char **argv)
{
    if (argc < 3)
        return usage("chgrp group path ...");
    gid_t gid;
    if (!group_id(argv[1], &gid)) {
        fprintf(stderr, "chgrp: unknown group: %s\n", argv[1]);
        return 1;
    }
    int status = 0;
    for (int i = 2; i < argc; ++i)
        if (chown(argv[i], (uid_t)-1, gid) < 0)
            status = failure("chgrp", argv[i]);
    return status;
}
