#include "storage.h"

int storage_mounts(FILE *stream, void (*visit)(const struct storage_mount *, void *),
                   void *data)
{
    char *line = NULL;
    size_t capacity = 0;
    errno = 0;
    while (getline(&line, &capacity, stream) >= 0) {
        /* mountinfo separates its variable optional fields with a literal dash. */
        char *separator = strstr(line, " - ");
        if (!separator)
            continue;
        *separator = '\0';
        char *rest;
        char *field = strtok_r(line, " ", &rest);
        for (unsigned i = 0; field && i < 4; ++i)
            field = strtok_r(NULL, " ", &rest);
        struct storage_mount entry = {.target = field};
        entry.options = strtok_r(NULL, " ", &rest);
        entry.type = strtok_r(separator + 3, " \n", &rest);
        entry.source = strtok_r(NULL, " \n", &rest);
        if (entry.target && entry.options && entry.type && entry.source)
            visit(&entry, data);
        errno = 0;
    }
    int status = feof(stream) && !ferror(stream) ? 0 : -1;
    free(line);
    return status;
}

bool storage_mount_matches(const char *escaped, const char *path)
{
    while (*escaped && *path) {
        unsigned char character = (unsigned char)*escaped++;
        if (character == '\\' && escaped[0] >= '0' && escaped[0] <= '3' &&
            escaped[1] >= '0' && escaped[1] <= '7' &&
            escaped[2] >= '0' && escaped[2] <= '7') {
            character = (unsigned char)((escaped[0] - '0') * 64 +
                                        (escaped[1] - '0') * 8 + escaped[2] - '0');
            escaped += 3;
        }
        if (character != (unsigned char)*path++)
            return false;
    }
    return *escaped == '\0' && *path == '\0';
}

int storage_probe(int fd, struct storage_signature *signature)
{
    unsigned char super[512];
    const char *type = NULL;
    const unsigned char *uuid = NULL;
    int result = read_at(fd, super, sizeof super, 0);
    if (result < 0)
        return -1;
    if (result && !memcmp(super, "XFSB", 4)) {
        type = "xfs";
        uuid = super + 32;
    } else if (result && super[510] == 0x55 && super[511] == 0xaa &&
               (!memcmp(super + 54, "FAT12   ", 8) ||
                !memcmp(super + 54, "FAT16   ", 8) ||
                !memcmp(super + 82, "FAT32   ", 8))) {
        type = "vfat";
    }
    if (!type) {
        result = read_at(fd, super, sizeof super, 1024);
        if (result < 0)
            return -1;
        if (result && super[56] == 0x53 && super[57] == 0xef) {
            uint32_t compatible = little32(super + 92);
            uint32_t incompatible = little32(super + 96);
            uint32_t readonly = little32(super + 100);
            type = (incompatible & 0x3c0) || (readonly & 0x478) ? "ext4" :
                   (compatible & 4) ? "ext3" : "ext2";
            uuid = super + 104;
        }
    }
    if (!type) {
        result = read_at(fd, super, sizeof super, 65536);
        if (result < 0)
            return -1;
        if (result && !memcmp(super + 64, "_BHRfS_M", 8)) {
            type = "btrfs";
            uuid = super + 32;
        }
    }
    if (!type) {
        unsigned char magic[10];
        for (off_t page = 4096; page <= 65536; page *= 2) {
            result = read_at(fd, magic, sizeof magic, page - sizeof magic);
            if (result < 0)
                return -1;
            if (result && !memcmp(magic, "SWAPSPACE2", sizeof magic)) {
                type = "swap";
                break;
            }
        }
    }
    *signature = (struct storage_signature){.type = type, .has_uuid = uuid != NULL};
    if (uuid)
        memcpy(signature->uuid, uuid, sizeof signature->uuid);
    return type != NULL;
}
