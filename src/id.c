#include "owner.h"

int main(int argc, char **argv)
{
    uid_t uid = geteuid();
    gid_t gid = getegid();
    if (argc == 2 && !strcmp(argv[1], "-u"))
        printf("%ju\n", (uintmax_t)uid);
    else if (argc == 2 && !strcmp(argv[1], "-g"))
        printf("%ju\n", (uintmax_t)gid);
    else if (argc == 1) {
        printf("uid=%ju gid=%ju", (uintmax_t)uid, (uintmax_t)gid);
        int count = getgroups(0, NULL);
        if (count < 0)
            return failure("id", "groups");
        if (count) {
            gid_t *groups = calloc((size_t)count, sizeof *groups);
            if (!groups)
                return failure("id", "groups");
            count = getgroups(count, groups);
            if (count < 0) {
                free(groups);
                return failure("id", "groups");
            }
            fputs(" groups=", stdout);
            for (int i = 0; i < count; ++i)
                printf("%s%ju", i ? "," : "", (uintmax_t)groups[i]);
            free(groups);
        }
        putchar('\n');
    } else
        return usage("id [-u|-g]");
    return finish_output("id", 0);
}
