#ifndef AGATE_OWNER_H
#define AGATE_OWNER_H

#include "util.h"
#include <grp.h>
#include <pwd.h>

static inline bool group_id(const char *name, gid_t *gid)
{
    uintmax_t id;
    if (number(name, &id)) {
        *gid = (gid_t)id;
        return (uintmax_t)*gid == id && *gid != (gid_t)-1;
    }
    struct group *group = getgrnam(name);
    if (!group)
        return false;
    *gid = group->gr_gid;
    return true;
}

#endif
