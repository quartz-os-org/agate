#include "util.h"
#include <libgen.h>

int main(int argc, char **argv)
{
    if (argc != 2)
        return usage("dirname path");
    puts(dirname(argv[1]));
    return finish_output("dirname", 0);
}
