#include "util.h"
#include <fcntl.h>

static FILE *open_part(const char *prefix, unsigned part)
{
    size_t length = strlen(prefix);
    char *path = malloc(length + 3);
    if (!path)
        return NULL;
    memcpy(path, prefix, length);
    path[length] = (char)('a' + part / 26);
    path[length + 1] = (char)('a' + part % 26);
    path[length + 2] = '\0';

    /* Refuse to overwrite an input file or an existing output piece. */
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0666);
    free(path);
    if (fd < 0)
        return NULL;
    FILE *out = fdopen(fd, "wb");
    if (!out)
        close(fd);
    return out;
}

int main(int argc, char **argv)
{
    uintmax_t limit = 1000;
    bool bytes = false;
    int opt;
    while ((opt = getopt(argc, argv, "l:b:")) != -1) {
        if (opt == '?' || !number(optarg, &limit) || !limit)
            return usage("split [-l lines|-b bytes] [file [prefix]]");
        bytes = opt == 'b';
    }
    if (argc - optind > 2)
        return usage("split [-l lines|-b bytes] [file [prefix]]");

    const char *path = optind == argc ? "-" : argv[optind];
    const char *prefix = argc - optind < 2 ? "x" : argv[optind + 1];
    FILE *in = input_file(path);
    if (!in)
        return failure("split", path);
    FILE *out = NULL;
    uintmax_t count = 0;
    unsigned part = 0;
    int status = 0;
    int byte;
    while ((byte = getc(in)) != EOF) {
        if (!out) {
            if (part == 26 * 26) {
                errno = EOVERFLOW;
                status = failure("split", "output suffix");
                break;
            }
            out = open_part(prefix, part++);
            if (!out) {
                status = failure("split", prefix);
                break;
            }
        }
        if (putc(byte, out) == EOF) {
            status = failure("split", prefix);
            break;
        }
        if ((bytes || byte == '\n') && ++count == limit) {
            if (fclose(out) == EOF)
                status = failure("split", prefix);
            out = NULL;
            count = 0;
            if (status)
                break;
        }
    }
    if (out && fclose(out) == EOF)
        status = failure("split", prefix);
    if (close_input(in) < 0)
        status = failure("split", path);
    return status;
}
