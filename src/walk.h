#ifndef AGATE_WALK_H
#define AGATE_WALK_H

#include "paths.h"
#include <dirent.h>

/* Each visitor sees a node before and after its children. */
typedef int (*visit_fn)(const char *, const struct stat *, size_t, bool, void *);

static inline int walk(const char *cmd, const char *path, size_t depth,
                       bool hidden, visit_fn visit, void *data)
{
    struct stat info;
    if (lstat(path, &info) < 0)
        return failure(cmd, path);

    int status = visit(path, &info, depth, false, data);
    struct dirent **entries;
    if (S_ISDIR(info.st_mode)) {
        int count = scandir(path, &entries, NULL, alphasort);
        if (count < 0)
            return failure(cmd, path);
        for (int i = 0; i < count; ++i) {
            const char *name = entries[i]->d_name;
            if (strcmp(name, ".") && strcmp(name, "..") && (hidden || *name != '.')) {
                char *child = join_path(path, name);
                if (!child)
                    status |= failure(cmd, path);
                else {
                    status |= walk(cmd, child, depth + 1, hidden, visit, data);
                    free(child);
                }
            }
            free(entries[i]);
        }
        free(entries);
    }
    return status | visit(path, &info, depth, true, data);
}

#endif
