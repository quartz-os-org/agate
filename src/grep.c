#include "util.h"
#include <regex.h>

int main(int argc, char **argv)
{
    int flags = REG_NOSUB;
    bool invert = false;
    bool numbered = false;
    bool quiet = false;
    int opt;
    while ((opt = getopt(argc, argv, "Einvq")) != -1) {
        switch (opt) {
        case 'E': flags |= REG_EXTENDED; break;
        case 'i': flags |= REG_ICASE; break;
        case 'n': numbered = true; break;
        case 'v': invert = true; break;
        case 'q': quiet = true; break;
        default: return usage("grep [-Einvq] pattern [file ...]");
        }
    }
    if (optind == argc)
        return usage("grep [-Einvq] pattern [file ...]");
    regex_t regex;
    int error = regcomp(&regex, argv[optind++], flags);
    if (error) {
        char message[256];
        regerror(error, &regex, message, sizeof message);
        fprintf(stderr, "grep: %s\n", message);
        return 2;
    }
    bool found = false;
    int status = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            failure("grep", path);
            status = 2;
            continue;
        }
        char *line = NULL;
        size_t capacity = 0;
        ssize_t length;
        uintmax_t index = 0;
        while ((length = getline(&line, &capacity, in)) >= 0) {
            ++index;
            bool newline = length && line[length - 1] == '\n';
            if (newline)
                line[length - 1] = '\0';
            bool match = regexec(&regex, line, 0, NULL, 0) == 0;
            if (match == invert)
                continue;
            found = true;
            if (quiet)
                break;
            if (argc - optind > 1)
                printf("%s:", path);
            if (numbered)
                printf("%ju:", index);
            fwrite(line, 1, (size_t)length - newline, stdout);
            putchar('\n');
        }
        free(line);
        bool read_failed = !feof(in) && !(found && quiet);
        if (close_input(in) < 0 || read_failed) {
            failure("grep", path);
            status = 2;
        }
        if (found && quiet)
            break;
    }
    regfree(&regex);
    return finish_output_with_error("grep", found && quiet ? 0 : status ? status : !found, 2);
}
