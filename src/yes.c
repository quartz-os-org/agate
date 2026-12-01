#include "util.h"

int main(int argc, char **argv)
{
    for (;;) {
        if (argc == 1 && putchar('y') == EOF)
            break;
        for (int i = 1; i < argc; ++i) {
            if ((i > 1 && putchar(' ') == EOF) || fputs(argv[i], stdout) == EOF)
                return failure("yes", "stdout");
        }
        if (putchar('\n') == EOF)
            break;
    }
    return failure("yes", "stdout");
}
