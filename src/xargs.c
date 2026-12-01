#include "util.h"
#include <ctype.h>
#include <fcntl.h>
#include <sys/wait.h>

static int run(char **args)
{
    pid_t child = fork();
    if (child < 0) {
        failure("xargs", "fork");
        return 1;
    }
    if (!child) {
        int fd = open("/dev/null", O_RDONLY);
        if (fd < 0 || dup2(fd, STDIN_FILENO) < 0) {
            failure("xargs", "stdin");
            _exit(125);
        }
        if (fd != STDIN_FILENO)
            close(fd);
        execvp(args[0], args);
        int status = errno == ENOENT ? 127 : 126;
        failure("xargs", args[0]);
        _exit(status);
    }
    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR)
            return failure("xargs", "wait");
    }
    if (WIFSIGNALED(status))
        return 125;
    status = WEXITSTATUS(status);
    if (status == 255)
        return 124;
    if (status == 126 || status == 127)
        return status;
    return status ? 123 : 0;
}

static int next_arg(bool nul, char **word)
{
    size_t size = 0;
    size_t capacity = 64;
    char *result = malloc(capacity);
    if (!result)
        return -1;
    int byte;
    int quote = 0;
    bool started = false;
    while ((byte = getchar()) != EOF) {
        if (nul ? byte == 0 : (!quote && isspace(byte))) {
            if (nul || started) {
                started = true;
                break;
            }
            continue;
        }
        started = true;
        if ((!nul && !byte) || (!nul && quote && byte == '\n')) {
            errno = EINVAL;
            goto error;
        }
        if (!nul && byte == '\\' && !quote) {
            byte = getchar();
            if (byte == EOF || !byte) {
                errno = EINVAL;
                goto error;
            }
        } else if (!nul && (byte == '\'' || byte == '"')) {
            if (!quote || byte == quote) {
                quote = quote ? 0 : byte;
                continue;
            }
        }
        if (size + 1 == capacity) {
            if (capacity > SIZE_MAX / 2) {
                errno = ENOMEM;
                goto error;
            }
            capacity *= 2;
            char *new_result = realloc(result, capacity);
            if (!new_result)
                goto error;
            result = new_result;
        }
        result[size++] = (char)byte;
    }
    if (ferror(stdin))
        goto error;
    if (quote) {
        errno = EINVAL;
        goto error;
    }
    if (!started) {
        free(result);
        return 0;
    }
    result[size] = '\0';
    *word = result;
    return 1;
error:
    free(result);
    return -1;
}

int main(int argc, char **argv)
{
    const char *syntax = "xargs [-0r] [-n count] [command [arg ...]]";
    bool nul = false;
    bool skip_empty = false;
    uintmax_t limit = 128;
    int opt;
    while ((opt = getopt(argc, argv, "+0rn:")) != -1) {
        if (opt == '0')
            nul = true;
        else if (opt == 'r')
            skip_empty = true;
        else if (opt != 'n' || !number(optarg, &limit) || !limit || limit > 65536)
            return usage(syntax);
    }
    size_t fixed = optind == argc ? 1 : (size_t)(argc - optind);
    char **args = calloc(fixed + (size_t)limit + 1, sizeof *args);
    if (!args)
        return failure("xargs", "arguments");
    if (optind == argc)
        args[0] = "echo";
    else
        memcpy(args, argv + optind, fixed * sizeof *args);

    int status = 0;
    bool ran = false;
    for (;;) {
        size_t count = 0;
        size_t bytes = 0;
        int next = 1;
        while (count < limit && bytes < 32768 &&
               (next = next_arg(nul, &args[fixed + count])) > 0) {
            bytes += strlen(args[fixed + count]) + 1;
            ++count;
        }
        if (next < 0)
            status = failure("xargs", "input");
        else if (count || (!ran && !skip_empty)) {
            int result = run(args);
            if (result)
                status = result;
            ran = true;
        }
        for (size_t i = 0; i < count; ++i) {
            free(args[fixed + i]);
            args[fixed + i] = NULL;
        }
        if (next <= 0 || (status && status != 123))
            break;
    }
    free(args);
    return status;
}
