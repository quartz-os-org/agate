#ifndef AGATE_STORAGE_H
#define AGATE_STORAGE_H

#include "util.h"
#include <fcntl.h>
#include <linux/fs.h>
#include <stdint.h>
#include <sys/ioctl.h>

/* Strings in a mount entry belong to the iterator and last for one callback. */
struct storage_mount {
    const char *target;
    const char *source;
    const char *type;
    const char *options;
};

struct storage_signature {
    const char *type;
    bool has_uuid;
    unsigned char uuid[16];
};

int storage_mounts(FILE *stream, void (*visit)(const struct storage_mount *, void *),
                   void *data);
bool storage_mount_matches(const char *escaped, const char *path);
/* Returns 1 when recognized, 0 when unknown, and -1 on an I/O error. */
int storage_probe(int fd, struct storage_signature *signature);

static inline uint32_t little32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

static inline uint64_t little64(const unsigned char *bytes)
{
    return little32(bytes) | (uint64_t)little32(bytes + 4) << 32;
}

static inline void store32(unsigned char *bytes, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        bytes[i] = (unsigned char)(value >> (8 * i));
}

/* Return 1 for a full read, 0 at end of input, or -1 on error. */
static inline int read_at(int fd, void *data, size_t length, off_t offset)
{
    unsigned char *cursor = data;
    while (length) {
        ssize_t count = pread(fd, cursor, length, offset);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            return (int)count;
        cursor += count;
        offset += count;
        length -= (size_t)count;
    }
    return 1;
}

static inline int disk_geometry(int fd, uint64_t *bytes, unsigned *sector)
{
    struct stat info;
    if (fstat(fd, &info) < 0)
        return -1;
    *sector = 512;
    if (S_ISREG(info.st_mode)) {
        *bytes = (uint64_t)info.st_size;
        return 0;
    }
    if (!S_ISBLK(info.st_mode)) {
        errno = ENOTBLK;
        return -1;
    }
    if (ioctl(fd, BLKGETSIZE64, bytes) < 0 || ioctl(fd, BLKSSZGET, sector) < 0)
        return -1;
    return 0;
}

#endif
