#include "util.h"
#include <sys/swap.h>

int main(int argc, char **argv)
{
    if (argc != 2 || argv[1][0] == '-')
        return usage("swapon DEVICE-OR-FILE");
    return swapon(argv[1], 0) < 0 ? failure("swapon", argv[1]) : 0;
}
