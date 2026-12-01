#include "util.h"
#include <math.h>
#include <time.h>

int main(int argc, char **argv)
{
    if (argc < 2)
        return usage("sleep seconds [...]");
    long double seconds = 0;
    for (int i = 1; i < argc; ++i) {
        char *end;
        long double value = strtold(argv[i], &end);
        if (end == argv[i] || *end || !isfinite(value) || value < 0)
            return usage("sleep seconds [...]");
        seconds += value;
    }
    if (seconds > 2147483647)
        return usage("sleep seconds [...]");
    struct timespec remaining = {(time_t)seconds, 0};
    remaining.tv_nsec = (long)((seconds - remaining.tv_sec) * 1000000000);
    while (nanosleep(&remaining, &remaining) < 0) {
        if (errno != EINTR)
            return failure("sleep", "nanosleep");
    }
    return 0;
}
