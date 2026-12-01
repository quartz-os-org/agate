#include "util.h"
#include <sys/utsname.h>

int main(int argc, char **argv)
{
    struct utsname info;
    const char *flags = "snrvm";
    bool selected[5] = {false};
    int opt;

    while ((opt = getopt(argc, argv, "asnrvm")) != -1) {
        if (opt == '?')
            return usage("uname [-asnrvm]");
        if (opt == 'a') {
            for (size_t i = 0; i < 5; ++i)
                selected[i] = true;
        } else {
            selected[strchr(flags, opt) - flags] = true;
        }
    }
    if (optind != argc)
        return usage("uname [-asnrvm]");
    if (!selected[0] && !selected[1] && !selected[2] && !selected[3] && !selected[4])
        selected[0] = true;
    if (uname(&info) < 0)
        return failure("uname", "system information");
    const char *fields[] = {info.sysname, info.nodename, info.release,
                            info.version, info.machine};
    const char *separator = "";
    for (size_t i = 0; i < 5; ++i) {
        if (selected[i]) {
            printf("%s%s", separator, fields[i]);
            separator = " ";
        }
    }
    putchar('\n');
    return finish_output("uname", 0);
}
