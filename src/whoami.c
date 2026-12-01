#include "util.h"
#include <pwd.h>

int main(int argc, char **argv)
{
    (void)argv;
    if (argc != 1)
        return usage("whoami");
    errno = 0;
    struct passwd *user = getpwuid(geteuid());
    if (!user) {
        if (!errno)
            errno = ENOENT;
        return failure("whoami", "effective user");
    }
    puts(user->pw_name);
    return finish_output("whoami", 0);
}
