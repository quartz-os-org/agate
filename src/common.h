#ifndef AGATE_COMMON_H
#define AGATE_COMMON_H

#include <stdio.h>
#include <string.h>

static inline void report_error(const char *command, const char *subject,
                                int error)
{
    fprintf(stderr, "%s: %s: %s\n", command, subject, strerror(error));
}

static inline int finish_output_with_error(const char *command, int status,
                                           int error_status)
{
    if (fflush(stdout) == EOF || ferror(stdout)) {
        fprintf(stderr, "%s: could not write standard output\n", command);
        return error_status;
    }
    return status;
}

static inline int finish_output(const char *command, int status)
{
    return finish_output_with_error(command, status, 1);
}

/* Keep one display line per name, including names with control bytes. */
static inline int print_path(const char *path)
{
    for (const unsigned char *byte = (const unsigned char *)path; *byte; ++byte) {
        if (*byte == '\\') {
            if (fputs("\\\\", stdout) == EOF)
                return -1;
        } else if (*byte < 32 || *byte == 127) {
            if (printf("\\x%02x", (unsigned int)*byte) < 0)
                return -1;
        } else if (putchar(*byte) == EOF) {
            return -1;
        }
    }
    return 0;
}

#endif
