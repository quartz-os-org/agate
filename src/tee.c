#include "util.h"

int main(int argc, char **argv)
{
    bool append = argc > 1 && !strcmp(argv[1], "-a");
    int start = append ? 2 : 1;
    FILE **outputs = calloc((size_t)argc, sizeof *outputs);
    if (!outputs)
        return failure("tee", "outputs");
    int status = 0;
    for (int i = start; i < argc; ++i) {
        outputs[i] = fopen(argv[i], append ? "ab" : "wb");
        if (!outputs[i])
            status = failure("tee", argv[i]);
    }
    char buffer[16384];
    size_t length;
    bool output_ok = true;
    while ((length = fread(buffer, 1, sizeof buffer, stdin)) > 0) {
        if (output_ok && fwrite(buffer, 1, length, stdout) != length) {
            status = failure("tee", "stdout");
            output_ok = false;
        }
        for (int i = start; i < argc; ++i) {
            if (outputs[i] && fwrite(buffer, 1, length, outputs[i]) != length) {
                status = failure("tee", argv[i]);
                fclose(outputs[i]);
                outputs[i] = NULL;
            }
        }
    }
    if (ferror(stdin))
        status = failure("tee", "stdin");
    for (int i = start; i < argc; ++i)
        if (outputs[i] && fclose(outputs[i]) == EOF)
            status = failure("tee", argv[i]);
    free(outputs);
    return finish_output("tee", status);
}
