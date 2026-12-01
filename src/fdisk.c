#include "storage.h"

static uint32_t crc32(const unsigned char *bytes, size_t length)
{
    uint32_t crc = UINT32_MAX;
    while (length--) {
        crc ^= *bytes++;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? UINT32_C(0xedb88320) : 0);
    }
    return ~crc;
}

static int invalid(const char *path)
{
    errno = EINVAL;
    return failure("fdisk", path);
}

static int list_gpt(int fd, const char *path, uint64_t sectors, unsigned sector)
{
    unsigned char *header = malloc(sector);
    if (!header)
        return failure("fdisk", path);
    int result = read_at(fd, header, sector, (off_t)sector);
    if (result != 1 || memcmp(header, "EFI PART", 8)) {
        free(header);
        return invalid(path);
    }

    uint32_t length = little32(header + 12);
    uint32_t header_crc = little32(header + 16);
    uint64_t first = little64(header + 40);
    uint64_t last = little64(header + 48);
    uint64_t table = little64(header + 72);
    uint32_t count = little32(header + 80);
    uint32_t entry_size = little32(header + 84);
    uint32_t table_crc = little32(header + 88);
    const uint64_t table_bytes = (uint64_t)count * entry_size;
    memset(header + 16, 0, 4);
    bool valid = length >= 92 && length <= sector && crc32(header, length) == header_crc &&
                 first <= last && last < sectors && table >= 2 && table < first &&
                 count && entry_size >= 128 && entry_size % 8 == 0 &&
                 table_bytes <= 16 * 1024 * 1024 &&
                 (table_bytes + sector - 1) / sector <= first - table &&
                 table <= (uint64_t)INT64_MAX / sector &&
                 table_bytes <= (uint64_t)INT64_MAX - table * sector;
    free(header);
    if (!valid)
        return invalid(path);

    unsigned char *entries = malloc((size_t)table_bytes);
    if (!entries)
        return failure("fdisk", path);
    result = read_at(fd, entries, (size_t)table_bytes, (off_t)(table * sector));
    if (result != 1 || crc32(entries, (size_t)table_bytes) != table_crc) {
        free(entries);
        return invalid(path);
    }

    puts("Table: GPT\nNumber\tStart\tEnd\tSectors");
    int status = 0;
    const unsigned char unused[16] = {0};
    for (uint32_t i = 0; i < count; ++i) {
        const unsigned char *entry = entries + (size_t)i * entry_size;
        if (!memcmp(entry, unused, sizeof unused))
            continue;
        uint64_t start = little64(entry + 32);
        uint64_t end = little64(entry + 40);
        if (start < first || end > last || start > end) {
            status = invalid(path);
            break;
        }
        printf("%" PRIu32 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
               i + 1, start, end, end - start + 1);
    }
    free(entries);
    return finish_output("fdisk", status);
}

static int list_disk(int fd, const char *path)
{
    uint64_t bytes;
    unsigned sector;
    if (disk_geometry(fd, &bytes, &sector) < 0)
        return failure("fdisk", path);
    if (sector < 512 || sector > 65536 || bytes < sector)
        return invalid(path);

    unsigned char mbr[512];
    if (read_at(fd, mbr, sizeof mbr, 0) != 1)
        return invalid(path);
    printf("Disk: %s\nBytes: %" PRIu64 "\nLogical sector: %u\n", path, bytes, sector);
    if (mbr[510] != 0x55 || mbr[511] != 0xaa) {
        puts("Table: none");
        return finish_output("fdisk", 0);
    }

    const uint64_t sectors = bytes / sector;
    for (unsigned i = 0; i < 4; ++i)
        if (mbr[446 + i * 16 + 4] == 0xee)
            return list_gpt(fd, path, sectors, sector);

    puts("Table: MBR\nNumber\tStart\tEnd\tSectors\tType");
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned char *entry = mbr + 446 + i * 16;
        if (!entry[4])
            continue;
        uint64_t start = little32(entry + 8);
        uint64_t count = little32(entry + 12);
        if (!count || !start || start >= sectors || count > sectors - start)
            return invalid(path);
        printf("%u\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%02x\n",
               i + 1, start, start + count - 1, count, entry[4]);
    }
    return finish_output("fdisk", 0);
}

static int create_image(const char *path, const char *size)
{
    uintmax_t mib;
    const uint32_t start = 2048;
    if (!number(size, &mib) || mib < 2 || mib > UINT32_MAX / 2048)
        return usage("fdisk --create-mbr IMAGE SIZE-MIB");

    /* Exclusive creation keeps this initial write operation off existing disks. */
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
    if (fd < 0)
        return failure("fdisk", path);
    unsigned char mbr[512] = {0};
    unsigned char *entry = mbr + 446;
    entry[1] = entry[5] = 0xfe;
    entry[2] = entry[3] = entry[6] = entry[7] = 0xff;
    entry[4] = 0x83;
    store32(entry + 8, start);
    store32(entry + 12, (uint32_t)(mib * 2048) - start);
    mbr[510] = 0x55;
    mbr[511] = 0xaa;

    int status = 0;
    if (ftruncate(fd, (off_t)(mib * 1024 * 1024)) < 0) {
        status = failure("fdisk", path);
    } else {
        size_t written = 0;
        while (written < sizeof mbr) {
            ssize_t count = write(fd, mbr + written, sizeof mbr - written);
            if (count < 0 && errno == EINTR)
                continue;
            if (count <= 0) {
                if (count == 0)
                    errno = EIO;
                status = failure("fdisk", path);
                break;
            }
            written += (size_t)count;
        }
        if (!status && fsync(fd) < 0)
            status = failure("fdisk", path);
    }
    if (close(fd) < 0 && !status)
        status = failure("fdisk", path);
    if (status)
        unlink(path);
    return status;
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "--create-mbr"))
        return create_image(argv[2], argv[3]);
    if (argc != 3 || strcmp(argv[1], "-l"))
        return usage("fdisk -l DEVICE-OR-IMAGE | fdisk --create-mbr IMAGE SIZE-MIB");
    int fd = open(argv[2], O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (fd < 0)
        return failure("fdisk", argv[2]);
    int status = list_disk(fd, argv[2]);
    close(fd);
    return status;
}
