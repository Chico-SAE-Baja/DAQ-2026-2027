#include "BajaFS.h"

// INITIALIZATION

/**
 * Mounts the file system on the SD card.
 * @return true if file system is succesfully begun
 * @return false if file already open or error occurs
 */
bool BajaFS::begin() {
    if (file_.isOpen()) {
        return false;
    }

    storageError_ = false;

    mounted_ = sd_.begin(SdioConfig(FIFO_SDIO));

    if (!mounted_) {
        storageError_ = true;
    }

    return mounted_;
}

/**
 * Checks if the current file system is mounted on the SD card.
 * @return true if file system is mounted
 * @return false otherwise
 */
bool BajaFS::isMounted() const {
    return mounted_;
}

// DIRECTORY MANAGEMENT

/**
 * Checks if a file exists on the SD card.
 * @param path The path of the file
 * @return true if file exists
 * @return false otherwise
 */
bool BajaFS::exists(const char* path) {
    if (!mounted_) {
        return false;
    }

    return sd_.exists(path);
}

/**
 * Creates a directory.
 * @param path The path of the directory
 * @return true if directory is created
 * @return false otherwise
 */
bool BajaFS::createDirectory(const char* path) {
    if (!mounted_ || file_.isOpen() || storageError_) {
        return false;
    }

    return sd_.mkdir(path);
}

// FILE MANAGEMENT

/**
 * Creates a file.
 * @param path The path of the file
 * @param preallocatedBytes The amount of bytes to allocate to the file (limited to 4GB [0xFFFFFFFFULL] for FAT32)
 * @return true if file is created
 * @return false otherwise
 */
bool BajaFS::createFile(const char *path, uint64_t preallocateBytes) {
    if (!mounted_ || file_.isOpen() || storageError_) {
        return false;
    }

    // Keep individual writes below 4GB for FAT32 compatibility
    if (preallocateBytes > 0xFFFFFFFFULL) {
        return false;
    }

    // O_RDWR = open for read and write, O_CREAT = create a new file, O_EXCL = fail if file exists
    if (!file_.open(path, O_RDWR | O_CREAT | O_EXCL)) {
        return false;
    }

    writePosition_ = 0;
    allocatedSize_ = 0;

    // Allocate space on SD card for file
    if (preallocateBytes > 0) {
        if (!file_.preAllocate(preallocateBytes) || !file_.seekSet(0)) {
            storageError_ = true;
            file_.close();
            return false;
        }

        allocatedSize_ = preallocateBytes;
    }

    return true;
}

bool BajaFS::close() {
    if (!file_.isOpen()) {
        return !storageError_;
    }

    // Store if file error has occured
    bool success = !storageError_;

    // Trim file to minimize file size before closing unless storage error has occurred
    if (success && !trim()) {
        return false;
    }

    // Sync all data on file to ensure no data is corrupted unless storage error has occurred
    if (success && !sync()) {
        return false;
    }

    // Attempt to close the current file even if theres an error
    if (!file_.close()) {
        return false;
    }

    if (!success) {
        storageError_ = true;
    }

    return success;
}

/**
 * Checks if a file is currently open.
 * @return true if a file is open
 * @return false otherwise
 */
bool BajaFS::isOpen() const {
    return file_.isOpen();
}

// DATA OPERATIONS

/**
 * Writes a chunk of data to the end of the current file.
 * @param data The binary data to be written to the file
 * @param length The length of the data in bytes
 * @return true if write is successful
 * @return false otherwise
 */
bool BajaFS::write(const void* data, size_t length) {
    if (!file_.isOpen() || storageError_) {
        return false;
    }

    if (length == 0) {
        return true;
    }

    if (data == nullptr) {
        return false;
    }

    // Prevent writing past the segment limit
    uint64_t limit = allocatedSize_ > 0 ? allocatedSize_ : 0xFFFFFFFFULL;

    if (writePosition_ > limit || length > limit - writePosition_) {
        return false;
    }

    size_t written = file_.write(data, length);

    if (written != length) {
        storageError_ = true;
        return false;
    }

    writePosition_ += written;

    return true;
}

/**
 * Overwrites data already written on the current file, then returns to the previous file position.
 * @param offset The file position to overwrite
 * @param data The data to write at the given position
 * @param length The length of the data in bytes
 * @return true if data is successfully overwritten
 * @return false otherwise
 */
bool BajaFS::overwrite(uint64_t offset, const void* data, size_t length) {
    if (!file_.isOpen() || storageError_) {
        return false;
    }

    if (length == 0) {
        return true;
    }

    if (data == nullptr) {
        return false;
    }

    // Prevent overwriting data that hasn't been written
    if (offset > writePosition_ || length > writePosition_ - offset) {
        return false;
    }


    if (allocatedSize_ != 0) {
        return false;
    }

    // Set file position to offset, previous file position is still
    // stored in writePosition_
    if (!file_.seekSet(offset)) {
        storageError_ = true;
        return false;
    }

    // Write data and store the result
    bool success = file_.write(data, length);

    // Return to previous file position and store the result
    bool returned = file_.seekSet(writePosition_);

    if (!success || !returned) {
        storageError_ = true;
        return false;
    }

    return true;
}

/**
 * Syncs the metadata of the current file. Should be done regularly to prevent corruption of written data.
 * @return true if sync succeeds
 * @return false otherwise
 */
bool BajaFS::sync() {
    if (!file_.isOpen() || storageError_) {
        return false;
    }

    if (!file_.sync()) {
        storageError_ = true;
        return false;
    }

    return true;
}

/**
 * Trims the allocated space of a file to it's current length.
 * @return true if trimming succeeds
 * @return false otherwise
 */
bool BajaFS::trim() {
    if (!file_.isOpen() || storageError_) {
        return false;
    }

    if (allocatedSize_ == 0) {
        return false;
    }

    // Set end of file to current write position then reset file position
    if (!file_.truncate(writePosition_) || !file_.seekSet(writePosition_)) {
        storageError_ = true;
        return false;
    }

    allocatedSize_ = 0;

    return true;
}

// STATUS

/**
 * Checks the amount of bytes that have been written to the current file.
 * @return The number of bytes
 */
uint64_t BajaFS::bytesWritten() const {
    return writePosition_;
}

/**
 * Checks whether there is currently a storage error.
 * @return true if there is an error
 * @return false otherwise
 */
bool BajaFS::hasError() const {
    return storageError_;
}

/**
 * Checks whether the current file is busy.
 * @return true if file is busy
 * @return false otherwise
 */
bool BajaFS::isBusy() {
    if (!file_.isOpen() || storageError_) {
        return false;
    }

    return file_.isBusy();
}