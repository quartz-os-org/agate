#include "paths.h"

static bool executable(const char *path)
{
    struct stat info;
    return stat(path, &info) == 0 && S_ISREG(info.st_mode) && access(path, X_OK) == 0;
}

static int locate(const char *name)
{
    if (strchr(name, '/')) {
        if (!executable(name))
            return 1;
        return puts(name) == EOF;
    }
    const char *part = getenv("PATH");
    if (!part)
        part = "/bin:/usr/bin";
    for (;;) {
        const char *end = strchr(part, ':');
        size_t length = end ? (size_t)(end - part) : strlen(part);
        char *dir = length ? strndup(part, length) : strdup(".");
        char *path = dir ? join_path(dir, name) : NULL;
        free(dir);
        if (!path)
            return failure("which", name);
        if (executable(path)) {
            int status = puts(path) == EOF;
            free(path);
            return status;
        }
        free(path);
        if (!end)
            return 1;
        part = end + 1;
    }
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return usage("which command ...");
    int status = 0;
    for (int i = 1; i < argc; ++i)
        status |= locate(argv[i]);
    return finish_output("which", status);
}
