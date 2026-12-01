#include "util.h"

static const char *classify(const unsigned char *bytes, size_t length)
{
    if (!length)
        return "empty";
    if (length >= 4 && !memcmp(bytes, "\177ELF", 4))
        return "ELF";
    if (length >= 8 && !memcmp(bytes, "\211PNG\r\n\032\n", 8))
        return "PNG image";
    if (length >= 5 && !memcmp(bytes, "%PDF-", 5))
        return "PDF document";
    if (length >= 2 && !memcmp(bytes, "\037\213", 2))
        return "gzip data";

    for (size_t i = 0; i < length; ++i)
        if ((bytes[i] < 32 && !strchr("\t\r\n\f\v", bytes[i])) ||
            bytes[i] == 0 || bytes[i] >= 127)
            return "data";
    return "ASCII text";
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return usage("file path ...");
    int status = 0;
    for (int i = 1; i < argc; ++i) {
        struct stat info;
        const char *kind = "special file";
        if (lstat(argv[i], &info) < 0) {
            status = failure("file", argv[i]);
            continue;
        }
        if (S_ISLNK(info.st_mode))
            kind = "symbolic link";
        if (S_ISDIR(info.st_mode))
            kind = "directory";
        if (S_ISREG(info.st_mode)) {
            FILE *in = fopen(argv[i], "rb");
            if (!in) {
                status = failure("file", argv[i]);
                continue;
            }
            unsigned char bytes[4096];
            size_t length = fread(bytes, 1, sizeof bytes, in);
            if (close_input(in) < 0) {
                status = failure("file", argv[i]);
                continue;
            }
            kind = classify(bytes, length);
        }
        print_path(argv[i]);
        printf(": %s\n", kind);
    }
    return finish_output("file", status);
}
