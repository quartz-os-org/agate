#include "util.h"
#include <regex.h>

struct script {
    regex_t regex;
    bool compiled;
    const char *replacement;
    char command;
    bool global;
    uintmax_t first;
    uintmax_t last;
};

/* A delimiter escaped with a backslash belongs to the pattern or replacement. */
static char *section(char **cursor, char delimiter, bool pattern)
{
    char *start = *cursor;
    char *out = start;
    char *p = start;
    while (*p && *p != delimiter) {
        if (*p == '\\' && p[1]) {
            if (pattern && p[1] == delimiter)
                ++p;
            else
                *out++ = *p++;
        }
        *out++ = *p++;
    }
    if (!*p)
        return NULL;
    *cursor = p + 1;
    *out = '\0';
    return start;
}

static bool compile(struct script *script, const char *pattern, int flags)
{
    int error = regcomp(&script->regex, pattern, flags);
    if (error) {
        char message[256];
        regerror(error, &script->regex, message, sizeof message);
        fprintf(stderr, "sed: %s\n", message);
        return false;
    }
    script->compiled = true;
    return true;
}

static bool parse(struct script *script, char *text, int flags)
{
    script->last = UINTMAX_MAX;
    if (*text >= '0' && *text <= '9') {
        errno = 0;
        script->first = strtoumax(text, &text, 10);
        script->last = script->first;
        if (*text == ',') {
            ++text;
            if (*text < '0' || *text > '9')
                return false;
            script->last = strtoumax(text, &text, 10);
        }
        if (errno || !script->first || script->last < script->first)
            return false;
    } else if (*text == '/') {
        ++text;
        char *pattern = section(&text, '/', true);
        if (!pattern || !compile(script, pattern, flags))
            return false;
    }

    script->command = *text;
    if (*text == 'd' || *text == 'p')
        return !text[1];
    if (*text != 's' || !text[1] || text[1] == '\\' || script->compiled)
        return false;

    char delimiter = text[1];
    text += 2;
    char *pattern = section(&text, delimiter, true);
    if (!pattern)
        return false;
    script->replacement = section(&text, delimiter, false);
    if (!script->replacement || (*text && strcmp(text, "g")))
        return false;
    script->global = *text == 'g';
    return compile(script, pattern, flags);
}

static void substitute(const struct script *script, const char *line)
{
    regmatch_t matches[10];
    int flags = 0;
    bool previous_nonempty = false;
    while (regexec(&script->regex, line, 10, matches, flags) == 0) {
        /* An empty match immediately after a nonempty match is skipped. */
        if (previous_nonempty && !matches[0].rm_so && !matches[0].rm_eo) {
            if (!*line)
                break;
            putchar((unsigned char)*line++);
            previous_nonempty = false;
            continue;
        }
        fwrite(line, 1, (size_t)matches[0].rm_so, stdout);
        for (const char *p = script->replacement; *p; ++p) {
            int group = *p == '&' ? 0 : -1;
            if (*p == '\\' && p[1]) {
                ++p;
                if (*p >= '1' && *p <= '9')
                    group = *p - '0';
            }
            if (group < 0)
                putchar((unsigned char)*p);
            else if (matches[group].rm_so >= 0)
                fwrite(line + matches[group].rm_so, 1,
                       (size_t)(matches[group].rm_eo - matches[group].rm_so), stdout);
        }
        line += matches[0].rm_eo;
        if (!script->global)
            break;
        previous_nonempty = matches[0].rm_so != matches[0].rm_eo;
        if (!previous_nonempty) {
            if (!*line)
                break;
            putchar((unsigned char)*line++);
        }
        flags = REG_NOTBOL;
    }
    fputs(line, stdout);
    putchar('\n');
}

int main(int argc, char **argv)
{
    const char *syntax = "sed [-nE] script [file ...]";
    int flags = 0;
    bool quiet = false;
    int opt;
    while ((opt = getopt(argc, argv, "nE")) != -1) {
        if (opt == 'n')
            quiet = true;
        else if (opt == 'E')
            flags = REG_EXTENDED;
        else
            return usage(syntax);
    }
    if (optind == argc)
        return usage(syntax);

    struct script script = {0};
    if (!parse(&script, argv[optind++], flags)) {
        if (script.compiled)
            regfree(&script.regex);
        return usage(syntax);
    }

    int status = 0;
    uintmax_t index = 0;
    for (int i = optind; i < argc || i == optind; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("sed", path);
            continue;
        }
        char *line = NULL;
        size_t capacity = 0;
        ssize_t length;
        while ((length = getline(&line, &capacity, in)) >= 0) {
            ++index;
            if (length && line[length - 1] == '\n')
                line[--length] = '\0';
            if (memchr(line, '\0', (size_t)length)) {
                fprintf(stderr, "sed: %s: embedded NUL in text input\n", path);
                status = 1;
                break;
            }
            bool selected = index >= script.first && index <= script.last;
            if (script.command != 's' && script.compiled)
                selected &= regexec(&script.regex, line, 0, NULL, 0) == 0;
            if (selected && script.command == 'p')
                puts(line);
            if (quiet || (selected && script.command == 'd'))
                continue;
            if (selected && script.command == 's')
                substitute(&script, line);
            else
                puts(line);
        }
        free(line);
        if (close_input(in) < 0)
            status = failure("sed", path);
    }
    if (script.compiled)
        regfree(&script.regex);
    return finish_output("sed", status);
}
