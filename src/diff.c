#include "lines.h"

static void emit(const struct line *lines, size_t start, size_t end, char prefix)
{
    for (size_t i = start; i < end; ++i) {
        printf("%c ", prefix);
        write_line(&lines[i]);
        if (!lines[i].newline)
            puts("\\ No newline at end of file");
    }
}

static bool same(const struct line *a, const struct line *b)
{
    return a->newline == b->newline && !compare_line(a, b);
}

static void range(size_t start, size_t end)
{
    if (start == end)
        printf("%zu", start);
    else if (end == start + 1)
        printf("%zu", end);
    else
        printf("%zu,%zu", start + 1, end);
}

int main(int argc, char **argv)
{
    bool brief = argc > 1 && !strcmp(argv[1], "-q");
    int start = brief ? 2 : 1;
    if (argc != start + 2)
        return usage("diff [-q] file file");

    struct lines a = {0};
    struct lines b = {0};
    int status = load_lines("diff", argv[start], &a);
    status |= load_lines("diff", argv[start + 1], &b);
    if (status) {
        status = 2;
        goto done;
    }

    /* One valid edit hunk covers the changed span between common edges. */
    size_t first = 0;
    size_t left = a.count;
    size_t right = b.count;
    while (first < left && first < right &&
           same(&a.items[first], &b.items[first]))
        ++first;
    while (left > first && right > first &&
           same(&a.items[left - 1], &b.items[right - 1])) {
        --left;
        --right;
    }
    status = left != first || right != first;
    if (status && brief) {
        printf("Files %s and %s differ\n", argv[start], argv[start + 1]);
    } else if (status) {
        range(first, left);
        putchar(left == first ? 'a' : right == first ? 'd' : 'c');
        range(first, right);
        putchar('\n');
        emit(a.items, first, left, '<');
        if (left != first && right != first)
            puts("---");
        emit(b.items, first, right, '>');
    }

done:
    free_lines(&a);
    free_lines(&b);
    return finish_output_with_error("diff", status, 2);
}
