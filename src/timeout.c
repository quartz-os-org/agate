#include "util.h"
#include <math.h>
#include <signal.h>
#include <sys/wait.h>
#include <time.h>

static struct timespec remaining(struct timespec deadline, struct timespec now)
{
    struct timespec result = {deadline.tv_sec - now.tv_sec,
                              deadline.tv_nsec - now.tv_nsec};
    if (result.tv_nsec < 0) {
        --result.tv_sec;
        result.tv_nsec += 1000000000;
    }
    if (result.tv_sec < 0)
        return (struct timespec){0, 0};
    return result;
}

int main(int argc, char **argv)
{
    if (argc < 3)
        return usage("timeout seconds command [arg ...]");
    char *end;
    double seconds = strtod(argv[1], &end);
    if (end == argv[1] || *end || !isfinite(seconds) || seconds < 0 ||
        seconds > 2147483647)
        return usage("timeout seconds command [arg ...]");

    sigset_t signals;
    sigset_t original;
    sigemptyset(&signals);
    sigaddset(&signals, SIGCHLD);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    sigaddset(&signals, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &signals, &original) < 0)
        return failure("timeout", "signals");

    struct timespec deadline;
    if (clock_gettime(CLOCK_MONOTONIC, &deadline) < 0)
        return failure("timeout", "clock");
    deadline.tv_sec += (time_t)seconds;
    deadline.tv_nsec += (long)((seconds - (time_t)seconds) * 1000000000);
    if (deadline.tv_nsec >= 1000000000) {
        ++deadline.tv_sec;
        deadline.tv_nsec -= 1000000000;
    }

    pid_t child = fork();
    if (child < 0)
        return failure("timeout", "fork");
    if (child == 0) {
        if (setpgid(0, 0) < 0 || sigprocmask(SIG_SETMASK, &original, NULL) < 0) {
            failure("timeout", "child setup");
            _exit(125);
        }
        execvp(argv[2], argv + 2);
        int status = errno == ENOENT ? 127 : 126;
        failure("timeout", argv[2]);
        _exit(status);
    }

    /* Both sides establish the group before any signal forwarding. */
    if (setpgid(child, child) < 0 && errno != EACCES && errno != ESRCH) {
        failure("timeout", "process group");
        kill(child, SIGKILL);
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR)
            continue;
        return 125;
    }

    bool timed_out = false;
    bool forced = false;
    int status;
    for (;;) {
        pid_t ended = waitpid(child, &status, forced ? 0 : WNOHANG);
        if (ended == child)
            break;
        if (ended < 0) {
            if (errno == EINTR)
                continue;
            failure("timeout", "wait");
            return 125;
        }
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) < 0) {
            failure("timeout", "clock");
            kill(-child, SIGKILL);
            while (waitpid(child, NULL, 0) < 0 && errno == EINTR)
                continue;
            return 125;
        }
        struct timespec delay = remaining(deadline, now);
        int signal = seconds ? sigtimedwait(&signals, NULL, &delay)
                             : sigwaitinfo(&signals, NULL);
        if (signal == SIGCHLD || (signal < 0 && errno == EINTR))
            continue;
        if (signal < 0 && errno == EAGAIN) {
            if (!timed_out) {
                timed_out = true;
                deadline = now;
                deadline.tv_sec += delay.tv_sec + 1;
                deadline.tv_nsec += delay.tv_nsec;
                if (deadline.tv_nsec >= 1000000000) {
                    ++deadline.tv_sec;
                    deadline.tv_nsec -= 1000000000;
                }
                signal = SIGTERM;
            } else {
                signal = SIGKILL;
                forced = true;
            }
        } else if (signal < 0) {
            failure("timeout", "signal wait");
            kill(-child, SIGKILL);
            while (waitpid(child, NULL, 0) < 0 && errno == EINTR)
                continue;
            return 125;
        }
        kill(-child, signal);
    }
    if (timed_out) {
        /* A leader may exit while a descendant still ignores SIGTERM. */
        kill(-child, SIGKILL);
        return 124;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
