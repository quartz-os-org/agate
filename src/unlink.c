#include "util.h"

int main(int argc, char **argv)
{
    if (argc != 2)
        return usage("unlink file");
    return unlink(argv[1]) < 0 ? failure("unlink", argv[1]) : 0;
}
