#include "util.h"
#include <sys/mount.h>

static void parse_options(char *input, unsigned long *flags, char *data)
{
    const struct {
        const char *set;
        const char *clear;
        unsigned long flag;
    } options[] = {
        {"ro", "rw", MS_RDONLY}, {"nosuid", "suid", MS_NOSUID},
        {"nodev", "dev", MS_NODEV}, {"noexec", "exec", MS_NOEXEC},
        {"sync", "async", MS_SYNCHRONOUS}, {"noatime", "atime", MS_NOATIME},
        {"nodiratime", "diratime", MS_NODIRATIME},
        {"relatime", "norelatime", MS_RELATIME},
    };
    char *rest;
    size_t length = 0;
    for (char *item = strtok_r(input, ",", &rest); item;
         item = strtok_r(NULL, ",", &rest)) {
        bool handled = strcmp(item, "defaults") == 0;
        for (size_t i = 0; !handled && i < sizeof options / sizeof options[0]; ++i) {
            if (!strcmp(item, options[i].set)) {
                *flags |= options[i].flag;
                handled = true;
            } else if (!strcmp(item, options[i].clear)) {
                *flags &= ~options[i].flag;
                handled = true;
            }
        }
        if (!handled) {
            if (length)
                data[length++] = ',';
            size_t size = strlen(item);
            memcpy(data + length, item, size);
            length += size;
        }
    }
    data[length] = '\0';
}

int main(int argc, char **argv)
{
    const char *syntax = "mount -t TYPE [-o OPTIONS] SOURCE TARGET";
    const char *type = NULL;
    const char *options = "";
    int option;
    while ((option = getopt(argc, argv, "t:o:")) != -1) {
        switch (option) {
        case 't': type = optarg; break;
        case 'o': options = optarg; break;
        default: return usage(syntax);
        }
    }
    if (!type || !*type || argc - optind != 2)
        return usage(syntax);
    char *input = strdup(options);
    char *data = malloc(strlen(options) + 1);
    if (!input || !data) {
        int status = failure("mount", "allocate options");
        free(input);
        free(data);
        return status;
    }
    unsigned long flags = 0;
    parse_options(input, &flags, data);
    const char *source = argv[optind];
    const char *target = argv[optind + 1];
    int status = mount(source, target, type, flags, *data ? data : NULL) < 0
                 ? failure("mount", target) : 0;
    free(input);
    free(data);
    return status;
}
