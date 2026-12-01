#include "common.h"

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static int nonhidden(const struct dirent *entry)
{
    return entry->d_name[0] != '.';
}

static int compare_names(const struct dirent **left, const struct dirent **right)
{
    return strcmp((*left)->d_name, (*right)->d_name);
}

static int list_directory(const char *path, int show_all)
{
    struct dirent **entries;
    int count = scandir(path, &entries, show_all ? NULL : nonhidden, compare_names);
    if (count < 0) {
        report_error("ls", path, errno);
        return 1;
    }

    int status = 0;
    for (int index = 0; index < count; ++index) {
        if (status == 0 &&
            (print_path(entries[index]->d_name) < 0 || putchar('\n') == EOF))
            status = 1;
        free(entries[index]);
    }
    free(entries);
    return status;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        puts("usage: ls [-ad] [--] [path ...]");
        return finish_output("ls", 0);
    }

    int show_all = 0;
    int entry_only = 0;
    int option;
    opterr = 0;
    while ((option = getopt(argc, argv, "+ad")) != -1) {
        switch (option) {
        case 'a':
            show_all = 1;
            break;
        case 'd':
            entry_only = 1;
            break;
        default:
            fputs("usage: ls [-ad] [--] [path ...]\n", stderr);
            return 2;
        }
    }

    int operands = argc - optind;
    if (operands == 0 && !entry_only)
        return finish_output("ls", list_directory(".", show_all));

    int status = 0;
    for (int index = 0; index < (operands ? operands : 1); ++index) {
        const char *path = operands ? argv[optind + index] : ".";
        struct stat info;
        if (lstat(path, &info) < 0) {
            report_error("ls", path, errno);
            status = 1;
            continue;
        }
        if (S_ISDIR(info.st_mode) && !entry_only) {
            if (operands > 1 && (print_path(path) < 0 || puts(":") == EOF))
                return 1;
            if (list_directory(path, show_all) != 0)
                status = 1;
        } else if (print_path(path) < 0 || putchar('\n') == EOF) {
            return 1;
        }
    }
    return finish_output("ls", status);
}
