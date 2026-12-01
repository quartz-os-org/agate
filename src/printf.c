#include "util.h"

static int escape(const char **cursor, bool *stop)
{
    const char *p = *cursor;
    int byte = (unsigned char)*p++;
    switch (byte) {
    case 'a': byte = '\a'; break;
    case 'b': byte = '\b'; break;
    case 'f': byte = '\f'; break;
    case 'n': byte = '\n'; break;
    case 'r': byte = '\r'; break;
    case 't': byte = '\t'; break;
    case 'v': byte = '\v'; break;
    case 'c': *stop = true; break;
    case '\\': break;
    default:
        if (byte >= '0' && byte <= '7') {
            byte -= '0';
            for (int i = 0; i < 2 && *p >= '0' && *p <= '7'; ++i)
                byte = byte * 8 + *p++ - '0';
        } else {
            putchar('\\');
        }
    }
    *cursor = p;
    return *stop ? 0 : putchar(byte);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return usage("printf format [arg ...]");
    int arg = 2;
    int previous;
    bool stop = false;
    do {
        previous = arg;
        for (const char *p = argv[1]; *p && !stop;) {
            int byte = (unsigned char)*p++;
            if (byte == '\\' && *p) {
                escape(&p, &stop);
                continue;
            }
            if (byte != '%') {
                putchar(byte);
                continue;
            }
            if (*p == '%') {
                ++p;
                putchar('%');
                continue;
            }
            if (!*p || !strchr("sbcdiuoxX", *p))
                return usage("printf: supported conversions are %% %s %b %c %d %i %u %o %x %X");
            int conversion = *p++;
            const char *value = arg < argc ? argv[arg++] : "";
            if (conversion == 's') {
                fputs(value, stdout);
            } else if (conversion == 'b') {
                while (*value && !stop) {
                    int current = (unsigned char)*value++;
                    if (current == '\\' && *value)
                        escape(&value, &stop);
                    else
                        putchar(current);
                }
            } else if (conversion == 'c') {
                putchar((unsigned char)*value);
            } else {
                char *end;
                errno = 0;
                if (conversion == 'd' || conversion == 'i') {
                    intmax_t number = strtoimax(value, &end, 0);
                    if (errno || *end)
                        return usage("printf: invalid numeric argument");
                    printf("%jd", number);
                } else {
                    uintmax_t number = strtoumax(value, &end, 0);
                    if (errno || *end)
                        return usage("printf: invalid numeric argument");
                    const char format[] = {'%', 'j', (char)conversion, '\0'};
                    printf(format, number);
                }
            }
        }
    } while (!stop && arg < argc && previous != arg);
    return finish_output("printf", 0);
}
