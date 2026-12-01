#include "storage.h"

struct selection {
    const char *target;
    bool found;
};

static void show_mount(const struct storage_mount *entry, void *data)
{
    struct selection *selected = data;
    if (selected->target && !storage_mount_matches(entry->target, selected->target))
        return;
    /* Retain the kernel's escaping in tabular output. */
    printf("%s\t%s\t%s\t%s\n", entry->target, entry->source, entry->type, entry->options);
    selected->found = true;
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && argv[1][0] != '/'))
        return usage("findmnt [ABSOLUTE-MOUNTPOINT]");
    FILE *mounts = fopen("/proc/self/mountinfo", "r");
    if (!mounts)
        return failure("findmnt", "/proc/self/mountinfo");
    struct selection selected = {.target = argc == 2 ? argv[1] : NULL};
    puts("TARGET\tSOURCE\tFSTYPE\tOPTIONS");
    int result = storage_mounts(mounts, show_mount, &selected);
    if (result < 0)
        result = failure("findmnt", "/proc/self/mountinfo");
    fclose(mounts);
    return finish_output("findmnt", result < 0 || (selected.target && !selected.found));
}
