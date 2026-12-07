
#pragma once

#include <Arduino.h>
#include <SdFat.h>

class BajaFS {
public:
    BajaFS() = default;

    // Initialization
    bool begin();
    bool isMounted() const;

    // Directory management
    bool exists(const char* path);
    bool createDirectory(const char* path);

    // File management
    bool createFile(const char* path, uint64_t preallocateBytes = 0);
    bool close();
    bool isOpen() const;

    // Data operations
    bool write(const void* data, size_t length);
    bool overwrite(uint64_t offset, const void* data, size_t length);
    bool sync();
    bool trim();

    // Status
    uint64_t bytesWritten() const;
    bool hasError() const;
    bool isBusy();

    // Prevent accidental copying of file handles.
    BajaFS(const BajaFS&) = delete;
    BajaFS& operator=(const BajaFS&) = delete;

private:
    SdFs sd_;
    FsFile file_;

    bool mounted_ = false;
    bool storageError_ = false;

    uint64_t writePosition_ = 0;
    uint64_t allocatedSize_ = 0;
};