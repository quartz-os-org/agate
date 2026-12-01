#include "lines.h"
#include <ctype.h>

static size_t key_size(const struct line *line)
{
    size_t i = 0;
    while (i < line->size && !isspace((unsigned char)line->data[i]))
        ++i;
    return i;
}

static int compare_key(const struct line *left, const struct line *right)
{
    struct line a = {.data = left->data, .size = key_size(left)};
    struct line b = {.data = right->data, .size = key_size(right)};
    return compare_line(&a, &b);
}

static void write_fields(const struct line *line, size_t start)
{
    for (size_t i = start; i < line->size;) {
        while (i < line->size && isspace((unsigned char)line->data[i]))
            ++i;
        if (i == line->size)
            break;
        size_t end = i;
        while (end < line->size && !isspace((unsigned char)line->data[end]))
            ++end;
        putchar(' ');
        fwrite(line->data + i, 1, end - i, stdout);
        i = end;
    }
}

static void trim_lines(struct lines *lines)
{
    for (size_t i = 0; i < lines->count; ++i) {
        struct line *line = &lines->items[i];
        size_t start = 0;
        while (start < line->size && isspace((unsigned char)line->data[start]))
            ++start;
        line->size -= start;
        memmove(line->data, line->data + start, line->size);
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return usage("join sorted-file sorted-file");
    struct lines a = {0};
    struct lines b = {0};
    int status = load_lines("join", argv[1], &a);
    status |= load_lines("join", argv[2], &b);
    trim_lines(&a);
    trim_lines(&b);
    size_t i = 0;
    size_t j = 0;
    while (!status && i < a.count && j < b.count) {
        int order = compare_key(&a.items[i], &b.items[j]);
        if (order < 0) {
            ++i;
        } else if (order > 0) {
            ++j;
        } else {
            size_t end = j;
            size_t key = key_size(&a.items[i]);
            while (end < b.count && !compare_key(&a.items[i], &b.items[end])) {
                fwrite(a.items[i].data, 1, key, stdout);
                write_fields(&a.items[i], key);
                write_fields(&b.items[end], key);
                putchar('\n');
                ++end;
            }
            ++i;
            if (i == a.count || compare_key(&a.items[i], &b.items[j]))
                j = end;
        }
    }
    free_lines(&a);
    free_lines(&b);
    return finish_output("join", status);
}
