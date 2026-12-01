#include "util.h"

struct sha256 {
    uint32_t state[8];
    uint64_t bytes;
    unsigned char block[64];
    size_t used;
};

/* SHA-256 round constants and initial state from FIPS 180-4. */
static const uint32_t constants[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t rotate(uint32_t word, unsigned bits)
{
    return (word >> bits) | (word << (32 - bits));
}

static void transform(struct sha256 *hash)
{
    uint32_t words[64];
    for (size_t i = 0; i < 16; ++i) {
        const unsigned char *bytes = hash->block + 4 * i;
        words[i] = (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 |
                   (uint32_t)bytes[2] << 8 | bytes[3];
    }
    for (size_t i = 16; i < 64; ++i) {
        uint32_t x = words[i - 15];
        uint32_t y = words[i - 2];
        uint32_t low = rotate(x, 7) ^ rotate(x, 18) ^ (x >> 3);
        uint32_t high = rotate(y, 17) ^ rotate(y, 19) ^ (y >> 10);
        words[i] = words[i - 16] + low + words[i - 7] + high;
    }

    uint32_t a = hash->state[0], b = hash->state[1], c = hash->state[2], d = hash->state[3];
    uint32_t e = hash->state[4], f = hash->state[5], g = hash->state[6], h = hash->state[7];
    for (size_t i = 0; i < 64; ++i) {
        uint32_t choose = (e & f) ^ (~e & g);
        uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        uint32_t first = h + (rotate(e, 6) ^ rotate(e, 11) ^ rotate(e, 25)) +
                         choose + constants[i] + words[i];
        uint32_t second = (rotate(a, 2) ^ rotate(a, 13) ^ rotate(a, 22)) + majority;
        h = g;
        g = f;
        f = e;
        e = d + first;
        d = c;
        c = b;
        b = a;
        a = first + second;
    }
    const uint32_t result[] = {a, b, c, d, e, f, g, h};
    for (size_t i = 0; i < 8; ++i)
        hash->state[i] += result[i];
}

static void update(struct sha256 *hash, const unsigned char *data, size_t count)
{
    hash->bytes += count;
    while (count) {
        size_t size = sizeof hash->block - hash->used;
        if (size > count)
            size = count;
        memcpy(hash->block + hash->used, data, size);
        hash->used += size;
        data += size;
        count -= size;
        if (hash->used == sizeof hash->block) {
            transform(hash);
            hash->used = 0;
        }
    }
}

static void finish(struct sha256 *hash)
{
    unsigned char padding[72] = {0x80};
    size_t size = hash->used < 56 ? 56 - hash->used : 120 - hash->used;
    uint64_t bits = hash->bytes * 8;
    for (size_t i = 0; i < 8; ++i)
        padding[size + i] = (unsigned char)(bits >> (56 - 8 * i));
    update(hash, padding, size + 8);
}

int main(int argc, char **argv)
{
    int arg = 1;
    if (argc > 1 && !strcmp(argv[1], "--"))
        ++arg;
    for (int i = arg; i < argc; ++i)
        if (argv[i][0] == '-' && argv[i][1] && arg == 1)
            return usage("sha256sum [--] [file ...]");

    int status = 0;
    for (int i = arg; i < argc || i == arg; ++i) {
        const char *path = i == argc ? "-" : argv[i];
        FILE *in = input_file(path);
        if (!in) {
            status = failure("sha256sum", path);
            continue;
        }
        struct sha256 hash = {
            .state = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19}
        };
        unsigned char buffer[16384];
        size_t length;
        while ((length = fread(buffer, 1, sizeof buffer, in)) > 0)
            update(&hash, buffer, length);
        if (close_input(in) < 0) {
            status = failure("sha256sum", path);
            continue;
        }
        finish(&hash);
        bool escaped = strpbrk(path, "\\\n\r") != NULL;
        if (escaped)
            putchar('\\');
        for (size_t j = 0; j < 8; ++j)
            printf("%08" PRIx32, hash.state[j]);
        fputs("  ", stdout);
        for (const char *p = path; *p; ++p) {
            if (*p == '\\' || *p == '\n' || *p == '\r') {
                putchar('\\');
                putchar(*p == '\n' ? 'n' : *p == '\r' ? 'r' : '\\');
            } else
                putchar((unsigned char)*p);
        }
        putchar('\n');
    }
    return finish_output("sha256sum", status);
}
