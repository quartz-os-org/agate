#ifndef AGATE_PATHS_H
#define AGATE_PATHS_H

#include "util.h"

static inline char *join_path(const char *directory, const char *name)
{
    size_t length = strlen(directory);
    size_t size = strlen(name);
    bool slash = length && directory[length - 1] != '/';
    if (length > SIZE_MAX - size - 2) {
        errno = ENOMEM;
        return NULL;
    }
    char *path = malloc(length + slash + size + 1);
    if (path) {
        memcpy(path, directory, length);
        if (slash)
            path[length++] = '/';
        memcpy(path + length, name, size + 1);
    }
    return path;
}

static inline char *destination(const char *source, const char *target)
{
    struct stat info;
    if (stat(target, &info) == 0 && S_ISDIR(info.st_mode)) {
        size_t end = strlen(source);
        while (end && source[end - 1] == '/')
            --end;
        size_t start = end;
        while (start && source[start - 1] != '/')
            --start;
        char *name = strndup(source + start, end - start);
        if (!name)
            return NULL;
        char *path = join_path(target, name);
        free(name);
        return path;
    }
    return strdup(target);
}

#endif
