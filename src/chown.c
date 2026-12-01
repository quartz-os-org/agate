#include "owner.h"

int main(int argc, char **argv)
{
    if (argc < 3)
        return usage("chown owner[:group] path ...");

    char *name = argv[1];
    char *group = strchr(name, ':');
    gid_t gid = (gid_t)-1;
    if (group) {
        *group++ = '\0';
        if (*group && !group_id(group, &gid)) {
            fprintf(stderr, "chown: unknown group: %s\n", group);
            return 1;
        }
    }

    uid_t uid = (uid_t)-1;
    uintmax_t id;
    if (number(name, &id)) {
        uid = (uid_t)id;
        if ((uintmax_t)uid != id || uid == (uid_t)-1)
            return usage("chown owner[:group] path ...");
    } else if (*name) {
        struct passwd *user = getpwnam(name);
        if (!user) {
            fprintf(stderr, "chown: unknown owner: %s\n", name);
            return 1;
        }
        uid = user->pw_uid;
    } else if (gid == (gid_t)-1) {
        return usage("chown owner[:group] path ...");
    }

    int status = 0;
    for (int i = 2; i < argc; ++i)
        if (chown(argv[i], uid, gid) < 0)
            status = failure("chown", argv[i]);
    return status;
}
