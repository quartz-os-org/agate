#ifndef AGATE_LINES_H
#define AGATE_LINES_H

#include "util.h"

struct line {
    char *data;
    size_t size;
    bool newline;
};

struct lines {
    struct line *items;
    size_t count;
    size_t capacity;
};

static inline void free_lines(struct lines *lines)
{
    for (size_t i = 0; i < lines->count; ++i)
        free(lines->items[i].data);
    free(lines->items);
}

static inline int read_lines(FILE *in, struct lines *lines)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    while ((length = getline(&line, &capacity, in)) >= 0) {
        if (lines->count == lines->capacity) {
            if (lines->capacity > SIZE_MAX / sizeof *lines->items / 2) {
                errno = ENOMEM;
                free(line);
                return -1;
            }
            size_t size = lines->capacity ? lines->capacity * 2 : 64;
            struct line *items = realloc(lines->items, size * sizeof *items);
            if (!items) {
                free(line);
                return -1;
            }
            lines->items = items;
            lines->capacity = size;
        }
        bool newline = length && line[length - 1] == '\n';
        if (newline)
            line[--length] = '\0';
        lines->items[lines->count++] = (struct line){line, (size_t)length, newline};
        line = NULL;
        capacity = 0;
    }
    free(line);
    return feof(in) && !ferror(in) ? 0 : -1;
}

static inline int load_lines(const char *cmd, const char *path, struct lines *lines)
{
    FILE *in = input_file(path);
    if (!in)
        return failure(cmd, path);
    int status = read_lines(in, lines) < 0 ? failure(cmd, path) : 0;
    if (close_input(in) < 0 && !status)
        status = failure(cmd, path);
    return status;
}

static inline int compare_line(const void *left, const void *right)
{
    const struct line *a = left;
    const struct line *b = right;
    size_t common = a->size < b->size ? a->size : b->size;
    int result = memcmp(a->data, b->data, common);
    return result ? result : (a->size > b->size) - (a->size < b->size);
}

static inline void write_line(const struct line *line)
{
    fwrite(line->data, 1, line->size, stdout);
    putchar('\n');
}

#endif
