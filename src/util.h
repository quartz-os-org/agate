#ifndef AGATE_UTIL_H
#define AGATE_UTIL_H

#include "common.h"
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static inline int usage(const char *syntax)
{
    fprintf(stderr, "usage: %s\n", syntax);
    return 2;
}

static inline int failure(const char *cmd, const char *name)
{
    report_error(cmd, name, errno);
    return 1;
}

static inline bool number(const char *s, uintmax_t *out)
{
    char *end;

    if (*s < '0' || *s > '9')
        return false;
    errno = 0;
    *out = strtoumax(s, &end, 10);
    return errno == 0 && *end == '\0';
}

static inline bool mode_number(const char *s, mode_t *mode)
{
    char *end;

    if (*s < '0' || *s > '7')
        return false;
    errno = 0;
    unsigned long n = strtoul(s, &end, 8);
    if (errno || *end || n > 07777)
        return false;
    *mode = (mode_t)n;
    return true;
}

static inline FILE *input_file(const char *name)
{
    return strcmp(name, "-") ? fopen(name, "rb") : stdin;
}

static inline int close_input(FILE *stream)
{
    int status = ferror(stream) ? -1 : 0;

    if (stream != stdin && fclose(stream) == EOF)
        status = -1;
    return status;
}

static inline int copy_stream(FILE *in, FILE *out)
{
    unsigned char buffer[16384];
    size_t count;

    while ((count = fread(buffer, 1, sizeof buffer, in)) != 0)
        if (fwrite(buffer, 1, count, out) != count)
            return -1;
    return ferror(in) ? -1 : 0;
}

#endif
