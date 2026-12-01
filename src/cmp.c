#include "util.h"

int main(int argc, char **argv)
{
    bool silent = argc > 1 && !strcmp(argv[1], "-s");
    int arg = silent ? 2 : 1;
    if (argc != arg + 2 || (!strcmp(argv[arg], "-") && !strcmp(argv[arg + 1], "-")))
        return usage("cmp [-s] file file");
    FILE *a = input_file(argv[arg]);
    if (!a) {
        failure("cmp", argv[arg]);
        return 2;
    }
    FILE *b = input_file(argv[arg + 1]);
    if (!b) {
        close_input(a);
        failure("cmp", argv[arg + 1]);
        return 2;
    }
    uintmax_t byte = 1;
    uintmax_t line = 1;
    int left;
    int right;
    for (;;) {
        left = getc(a);
        right = getc(b);
        if (left != right || left == EOF)
            break;
        ++byte;
        line += left == '\n';
    }
    int status = left != right;
    if (ferror(a) || ferror(b)) {
        failure("cmp", ferror(a) ? argv[arg] : argv[arg + 1]);
        status = 2;
    } else if (status && !silent) {
        if (left == EOF || right == EOF)
            fprintf(stderr, "cmp: EOF on %s\n", argv[left == EOF ? arg : arg + 1]);
        else
            printf("%s %s differ: byte %ju, line %ju\n",
                   argv[arg], argv[arg + 1], byte, line);
    }
    int a_status = close_input(a);
    int b_status = close_input(b);
    if ((a_status < 0 || b_status < 0) && status != 2) {
        failure("cmp", a_status < 0 ? argv[arg] : argv[arg + 1]);
        status = 2;
    }
    return finish_output_with_error("cmp", status, 2);
}
