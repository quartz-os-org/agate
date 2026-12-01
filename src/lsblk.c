#include "util.h"
#include <dirent.h>
#include <limits.h>

static bool read_field(const char *name, const char *key, char *value, size_t size)
{
    char path[PATH_MAX];
    if (snprintf(path, sizeof path, "/sys/class/block/%s/%s", name, key) >=
        (int)sizeof path)
        return false;
    FILE *stream = fopen(path, "r");
    if (!stream)
        return false;
    bool found = fgets(value, (int)size, stream) != NULL;
    fclose(stream);
    if (found)
        value[strcspn(value, "\n")] = '\0';
    return found;
}

int main(int argc, char **argv)
{
    if (argc != 1)
        return usage("lsblk");
    (void)argv;
    struct dirent **entries;
    int count = scandir("/sys/class/block", &entries, NULL, alphasort);
    if (count < 0)
        return failure("lsblk", "/sys/class/block");

    puts("NAME\tMAJ:MIN\tSIZE-BYTES\tTYPE");
    for (int i = 0; i < count; ++i) {
        const char *name = entries[i]->d_name;
        char size[32], device[32], partition[32];
        uintmax_t sectors;
        if (name[0] != '.' && read_field(name, "size", size, sizeof size) &&
            read_field(name, "dev", device, sizeof device) &&
            number(size, &sectors) && sectors <= UINTMAX_MAX / 512) {
            const char *type = "disk";
            if (read_field(name, "partition", partition, sizeof partition))
                type = "part";
            else if (strncmp(name, "loop", 4) == 0)
                type = "loop";
            else if (strncmp(name, "dm-", 3) == 0)
                type = "dm";
            printf("%s\t%s\t%" PRIuMAX "\t%s\n", name, device, sectors * 512, type);
        }
        free(entries[i]);
    }
    free(entries);
    return finish_output("lsblk", 0);
}
