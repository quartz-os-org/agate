#include "util.h"
#include <time.h>

int main(int argc, char **argv)
{
    const char *format = "%a %b %e %H:%M:%S %Z %Y";
    bool utc = false;
    int arg = 1;

    if (arg < argc && !strcmp(argv[arg], "-u")) {
        ++arg;
        utc = true;
    }
    if (arg < argc && argv[arg][0] == '+')
        format = argv[arg++] + 1;
    if (arg != argc)
        return usage("date [-u] [+format]");
    time_t now = time(NULL);
    struct tm date;
    if (now == (time_t)-1 || !(utc ? gmtime_r(&now, &date) : localtime_r(&now, &date)))
        return failure("date", "current time");
    char output[8192];
    if (*format && !strftime(output, sizeof output, format, &date)) {
        fprintf(stderr, "date: format produced no output or exceeded buffer\n");
        return 1;
    }
    puts(*format ? output : "");
    return finish_output("date", 0);
}
