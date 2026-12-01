#include "util.h"

int main(int argc, char **argv)
{
    bool all = false;
    int arg = 1;
    if (argc >= 3 && !strcmp(argv[1], "-b")) {
        if (strcmp(argv[2], "a") && strcmp(argv[2], "t"))
            return usage("nl [-b a|t] [file]");
        all = argv[2][0] == 'a';
        arg = 3;
    }
    if (argc > arg + 1)
        return usage("nl [-b a|t] [file]");
    const char *path = arg == argc ? "-" : argv[arg];
    FILE *in = input_file(path);
    if (!in)
        return failure("nl", path);
    char *line = NULL;
    size_t capacity = 0;
    uintmax_t number = 0;
    ssize_t length;
    while ((length = getline(&line, &capacity, in)) >= 0) {
        if (all || length > 1 || *line != '\n')
            printf("%6ju\t", ++number);
        else
            fputs("      \t", stdout);
        fwrite(line, 1, (size_t)length, stdout);
    }
    free(line);
    bool failed = !feof(in);
    int status = close_input(in) < 0 || failed ? failure("nl", path) : 0;
    return finish_output("nl", status);
}
