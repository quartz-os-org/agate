#include "util.h"

static int next_byte(const unsigned char **cursor)
{
    const unsigned char *p = *cursor;
    int value = *p++;
    if (value == '\\' && *p) {
        value = *p++;
        switch (value) {
        case 'n': value = '\n'; break;
        case 't': value = '\t'; break;
        case 'r': value = '\r'; break;
        default: break;
        }
    }
    *cursor = p;
    return value;
}

static size_t expand(const char *text, unsigned char set[256])
{
    const unsigned char *cursor = (const unsigned char *)text;
    size_t size = 0;
    while (*cursor) {
        int first = next_byte(&cursor);
        int last = first;
        if (*cursor == '-' && cursor[1]) {
            ++cursor;
            last = next_byte(&cursor);
        }
        if (last < first || (size_t)(last - first + 1) > 256 - size)
            return 0;
        for (int i = first; i <= last; ++i)
            set[size++] = (unsigned char)i;
    }
    return size;
}

int main(int argc, char **argv)
{
    bool remove = argc > 1 && !strcmp(argv[1], "-d");
    bool squeeze = argc > 1 && !strcmp(argv[1], "-s");
    bool single = remove || squeeze;
    if (argc != 3)
        return usage("tr set1 set2 | tr [-d|-s] set");
    unsigned char first[256], second[256];
    size_t count = expand(argv[single ? 2 : 1], first);
    size_t replacements = single ? 0 : expand(argv[2], second);
    if (!count || (!single && !replacements))
        return usage("tr set1 set2 | tr [-d|-s] set");

    int map[256];
    bool member[256] = {false};
    for (int i = 0; i < 256; ++i)
        map[i] = i;
    for (size_t i = 0; i < count; ++i) {
        member[first[i]] = true;
        if (!single)
            map[first[i]] = second[i < replacements ? i : replacements - 1];
    }

    int previous = EOF;
    int byte;
    while ((byte = getchar()) != EOF) {
        if (member[byte] && (remove || (squeeze && previous == byte)))
            continue;
        if (putchar(map[byte]) == EOF)
            return failure("tr", "stdout");
        previous = byte;
    }
    return finish_output("tr", ferror(stdin) ? failure("tr", "stdin") : 0);
}
