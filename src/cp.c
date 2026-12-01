#include "copy.h"

int main(int argc, char **argv)
{
    if (argc != 3)
        return usage("cp source destination");
    return copy_file("cp", argv[1], argv[2], false, 0);
}
