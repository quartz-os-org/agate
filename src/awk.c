#include "util.h"
#include <ctype.h>
#include <regex.h>

enum item_type { RECORD, FIELD, RECORD_NUMBER, FIELD_COUNT, STRING };

struct item {
    enum item_type type;
    uintmax_t field;
    char *text;
};

struct program {
    regex_t pattern;
    bool has_pattern;
    struct item *items;
    size_t count;
};

struct field {
    const char *text;
    size_t size;
};

static const char *spaces(const char *p)
{
    while (isspace((unsigned char)*p))
        ++p;
    return p;
}

static char *string(const char **cursor, char delimiter, bool regex)
{
    const char *p = *cursor + 1;
    char *text = malloc(strlen(p) + 1);
    if (!text)
        return NULL;
    size_t size = 0;
    while (*p && *p != delimiter) {
        int byte = (unsigned char)*p++;
        if (byte == '\\' && *p) {
            int escaped = (unsigned char)*p++;
            if (regex && escaped != delimiter)
                text[size++] = '\\';
            if (!regex && escaped == 'n')
                byte = '\n';
            else if (!regex && escaped == 't')
                byte = '\t';
            else
                byte = escaped;
        }
        text[size++] = (char)byte;
    }
    if (!*p) {
        free(text);
        return NULL;
    }
    text[size] = '\0';
    *cursor = p + 1;
    return text;
}

static bool parse(struct program *program, const char *text)
{
    const char *p = spaces(text);
    if (*p == '/') {
        char *regex = string(&p, '/', true);
        if (!regex)
            return false;
        int status = regcomp(&program->pattern, regex, REG_EXTENDED | REG_NOSUB);
        free(regex);
        if (status)
            return false;
        program->has_pattern = true;
        p = spaces(p);
        if (!*p)
            return true;
    }
    if (*p != '{')
        return false;
    p = spaces(p + 1);
    if (strncmp(p, "print", 5) ||
        (isalnum((unsigned char)p[5]) || p[5] == '_'))
        return false;
    p = spaces(p + 5);
    if (*p == '}')
        return !*spaces(p + 1);

    program->items = calloc(strlen(p) + 1, sizeof *program->items);
    if (!program->items)
        return false;

    for (;;) {
        struct item *item = &program->items[program->count++];
        if (*p == '"') {
            item->type = STRING;
            item->text = string(&p, '"', false);
            if (!item->text)
                return false;
        } else if (*p == '$') {
            ++p;
            if (*p < '0' || *p > '9')
                return false;
            char *end;
            errno = 0;
            item->field = strtoumax(p, &end, 10);
            if (errno)
                return false;
            item->type = item->field ? FIELD : RECORD;
            p = end;
        } else if (!strncmp(p, "NR", 2) || !strncmp(p, "NF", 2)) {
            item->type = p[1] == 'R' ? RECORD_NUMBER : FIELD_COUNT;
            p += 2;
        } else {
            return false;
        }
        p = spaces(p);
        if (*p == '}')
            return !*spaces(p + 1);
        if (*p != ',')
            return false;
        p = spaces(p + 1);
    }
}

static struct field next_field(const char **cursor, int separator)
{
    const char *start = *cursor;
    if (separator == ' ')
        start = spaces(start);
    const char *end = start;
    while (*end && (separator == ' ' ? !isspace((unsigned char)*end) :
                                       (unsigned char)*end != separator))
        ++end;
    /* A final delimiter in the explicit-separator case adds an empty field. */
    *cursor = *end ? end + 1 : NULL;
    return (struct field){start, (size_t)(end - start)};
}

static void execute(const struct program *program, const char *record, int separator,
                    uintmax_t index)
{
    if (!program->count) {
        puts(record);
        return;
    }
    for (size_t i = 0; i < program->count; ++i) {
        const struct item *item = &program->items[i];
        if (i)
            putchar(' ');
        switch (item->type) {
        case RECORD:
            fputs(record, stdout);
            break;
        case STRING:
            fputs(item->text, stdout);
            break;
        case RECORD_NUMBER:
            printf("%ju", index);
            break;
        case FIELD:
        case FIELD_COUNT: {
            const char *cursor = record;
            uintmax_t count = 0;
            if (!*record)
                cursor = NULL;
            while (cursor && (separator != ' ' || *spaces(cursor))) {
                struct field field = next_field(&cursor, separator);
                if (++count == item->field) {
                    fwrite(field.text, 1, field.size, stdout);
                    break;
                }
            }
            if (item->type == FIELD_COUNT)
                printf("%ju", count);
            break;
        }
        }
    }
    putchar('\n');
}

static int records(const struct program *program, FILE *input, const char *path,
                   int separator, uintmax_t *index)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int status = 0;
    while ((length = getline(&line, &capacity, input)) >= 0) {
        ++*index;
        if (length && line[length - 1] == '\n')
            line[--length] = '\0';
        if (memchr(line, '\0', (size_t)length)) {
            fprintf(stderr, "awk: %s: embedded NUL in text input\n", path);
            status = 1;
            break;
        }
        if (!program->has_pattern || regexec(&program->pattern, line, 0, NULL, 0) == 0)
            execute(program, line, separator, *index);
    }
    free(line);
    if (!status && !feof(input))
        status = failure("awk", path);
    return status;
}

int main(int argc, char **argv)
{
    const char *syntax = "awk [-F separator] program [file ...]";
    int separator = ' ';
    int opt;
    while ((opt = getopt(argc, argv, "F:")) != -1) {
        if (opt != 'F' || strlen(optarg) != 1)
            return usage(syntax);
        separator = (unsigned char)optarg[0];
    }
    if (optind == argc)
        return usage(syntax);
    struct program program = {0};
    int status = 0;
    if (!parse(&program, argv[optind++])) {
        fprintf(stderr, "awk: expected [/regex/] { print [item, ...] }\n");
        status = 2;
        goto done;
    }

    uintmax_t index = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *input = input_file(path);
        if (!input) {
            status = failure("awk", path);
            continue;
        }
        status |= records(&program, input, path, separator, &index);
        if (close_input(input) < 0)
            status = failure("awk", path);
    }
done:
    for (size_t i = 0; i < program.count; ++i)
        free(program.items[i].text);
    free(program.items);
    if (program.has_pattern)
        regfree(&program.pattern);
    return finish_output("awk", status);
}
