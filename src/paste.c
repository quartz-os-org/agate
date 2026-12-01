#include "util.h"

int main(int argc, char **argv)
{
    int arg = 1;
    int delimiter = '\t';
    if (argc > 2 && !strcmp(argv[1], "-d") && strlen(argv[2]) == 1) {
        delimiter = (unsigned char)argv[2][0];
        arg = 3;
    }
    size_t count = argc == arg ? 1 : (size_t)(argc - arg);
    FILE **files = calloc(count, sizeof *files);
    if (!files)
        return failure("paste", "inputs");
    int status = 0;
    for (size_t i = 0; i < count; ++i) {
        const char *name = argc == arg ? "-" : argv[arg + i];
        files[i] = input_file(name);
        if (!files[i]) {
            status = failure("paste", name);
            break;
        }
    }
    char *line = NULL;
    size_t capacity = 0;
    while (!status) {
        bool any = false;
        size_t next_column = 0;
        for (size_t i = 0; i < count; ++i) {
            ssize_t length = getline(&line, &capacity, files[i]);
            if (length < 0) {
                if (!feof(files[i]))
                    status = failure("paste", "input");
                continue;
            }
            while (next_column < i) {
                putchar(delimiter);
                ++next_column;
            }
            any = true;
            if (length && line[length - 1] == '\n')
                --length;
            fwrite(line, 1, (size_t)length, stdout);
        }
        if (!any)
            break;
        while (++next_column < count)
            putchar(delimiter);
        putchar('\n');
    }
    for (size_t i = 0; i < count; ++i)
        if (files[i] && close_input(files[i]) < 0)
            status = failure("paste", "input");
    free(line);
    free(files);
    return finish_output("paste", status);
}
