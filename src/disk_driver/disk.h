#ifndef DISK_DRIVER_H
#define DISK_DRIVER_H

#include <cstdint>
#include <cstring>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
constexpr int SECTOR_SIZE = 512;

struct disk {
    int fd=-1;
    uint64_t size;
    uint8_t* base = nullptr;
    int open(std::string path) {
        close_all();
        fd = ::open(path.c_str(), O_RDWR);
        if(fd < 0) return 1;
        struct stat st;
        if (fstat(fd, &st) != 0 || st.st_size == 0) { close_all(); return 1; }
        size = (size_t)st.st_size;
        void* p = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (p == MAP_FAILED) { close_all(); return 1; }
        base = (uint8_t*)p;
        return 0;
    }
    uint64_t sectors() {
        return size / SECTOR_SIZE;
    }
    int read(uint64_t lba, uint32_t n, void* dst) {
        if (lba > sectors() || n > sectors() - lba) return 1;
        memcpy(dst, base + lba * SECTOR_SIZE, (size_t)n * SECTOR_SIZE);
        return 0;
    }
    int write(uint64_t lba, uint32_t n, const void* src) {
        if (lba > sectors() || n > sectors() - lba) return 1;
        memcpy(base + lba * SECTOR_SIZE, src, (size_t)n * SECTOR_SIZE);
        return 0;
    }
    void flush() {
        if (base) msync(base, size, MS_SYNC);
    }

    void close_all() {
        if (base) { munmap(base, size); base = nullptr; }
        if (fd >= 0) { ::close(fd); fd = -1; }
        size = 0;
    }
    ~disk() { close_all(); }
};

#endif