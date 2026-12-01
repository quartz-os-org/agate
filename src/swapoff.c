#include "util.h"
#include <sys/swap.h>

int main(int argc, char **argv)
{
    if (argc != 2 || argv[1][0] == '-')
        return usage("swapoff DEVICE-OR-FILE");
    return swapoff(argv[1]) < 0 ? failure("swapoff", argv[1]) : 0;
}
