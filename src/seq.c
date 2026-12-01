#include "util.h"
#include <math.h>

int main(int argc, char **argv)
{
    long double values[] = {1, 1, 1};
    if (argc < 2 || argc > 4)
        return usage("seq [first [increment]] last");
    for (int i = 1; i < argc; ++i) {
        char *end;
        long double value = strtold(argv[i], &end);
        if (end == argv[i] || *end || !isfinite(value))
            return usage("seq [first [increment]] last");
        values[i == argc - 1 ? 2 : i - 1] = value;
    }
    long double current = values[0];
    long double step = values[1];
    long double last = values[2];
    if (!step)
        return usage("seq [first [increment]] last");
    while (step > 0 ? current <= last : current >= last) {
        if (printf("%.15Lg\n", current) < 0)
            return failure("seq", "stdout");
        if (current == last)
            break;
        long double next = current + step;
        if (next == current) {
            fprintf(stderr, "seq: increment too small at %.15Lg\n", current);
            return 1;
        }
        current = next;
    }
    return finish_output("seq", 0);
}
