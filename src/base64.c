#include "util.h"
#include <ctype.h>

static const char alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int encode(FILE *input)
{
    unsigned char bytes[3];
    size_t size;
    unsigned column = 0;
    while ((size = fread(bytes, 1, sizeof bytes, input)) != 0) {
        unsigned a = bytes[0];
        unsigned b = size > 1 ? bytes[1] : 0;
        unsigned c = size > 2 ? bytes[2] : 0;
        putchar(alphabet[a >> 2]);
        putchar(alphabet[((a & 3) << 4) | (b >> 4)]);
        putchar(size > 1 ? alphabet[((b & 15) << 2) | (c >> 6)] : '=');
        putchar(size > 2 ? alphabet[c & 63] : '=');
        column += 4;
        if (column == 76) {
            putchar('\n');
            column = 0;
        }
        if (ferror(stdout))
            return -1;
    }
    if (column)
        putchar('\n');
    return ferror(input) || ferror(stdout) ? -1 : 0;
}

static int decode(FILE *input)
{
    unsigned group[4];
    unsigned size = 0;
    bool padded = false;
    int byte;
    while ((byte = getc(input)) != EOF) {
        if (isspace(byte))
            continue;
        const char *digit = byte ? strchr(alphabet, byte) : NULL;
        if (padded || (!digit && byte != '='))
            goto invalid;
        group[size++] = byte == '=' ? 64 : (unsigned)(digit - alphabet);
        if (size < 4)
            continue;
        unsigned a = group[0], b = group[1], c = group[2], d = group[3];
        if (a == 64 || b == 64 ||
            (c == 64 && (d != 64 || (b & 15))) ||
            (c != 64 && d == 64 && (c & 3)))
            goto invalid;
        putchar((a << 2) | (b >> 4));
        if (c != 64)
            putchar((b << 4) | (c >> 2));
        if (d != 64)
            putchar((c << 6) | d);
        if (ferror(stdout))
            return -1;
        padded = c == 64 || d == 64;
        size = 0;
    }
    if (size)
        goto invalid;
    return ferror(input) ? -1 : 0;

invalid:
    errno = EINVAL;
    return -1;
}

int main(int argc, char **argv)
{
    bool reverse = argc > 1 && !strcmp(argv[1], "-d");
    int arg = reverse ? 2 : 1;
    if (argc > arg + 1)
        return usage("base64 [-d] [file]");
    const char *path = arg == argc ? "-" : argv[arg];
    FILE *in = input_file(path);
    if (!in)
        return failure("base64", path);
    int status = (reverse ? decode(in) : encode(in)) < 0 ? failure("base64", path) : 0;
    if (close_input(in) < 0 && !status)
        status = failure("base64", path);
    return finish_output("base64", status);
}
