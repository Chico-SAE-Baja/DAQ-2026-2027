#include "LogFormat.h"
#include <string.h>

/**
* Main translator between C++ objects in the Teensy's memory
* and a standardized sequence of bytes that can be stored on
* the SD card and interpreted by another program.
*/
namespace LogFormat {

    /**
     * Writes an integer in little-endian byte order. Guarantees the endianness of the file system.
     * @param out 
     * @param value
     * @param length 
     */
    void putLE(uint8_t* out, uint64_t value, size_t length) {
        for (size_t i = 0; i < length; ++i) {
            out[i] = static_cast<uint8_t>(value);
            value >>= 8;
        }
    }

    // Performs CRC-32/ISO-HDLC calculations to check files for corruption after the fact
    uint32_t crc32(const uint8_t *data, size_t length) {

        uint32_t crc = 0xFFFFFFFFu;

        for (size_t i = 0; i < length; ++i) {
            crc ^= data[i];

            for (uint8_t bit = 0; bit < 8; ++bit) {
                crc = (crc >> 1) ^
                    ((crc & 1u) ? 0xEDB88320u : 0u);
            }
        }

        return crc ^ 0xFFFFFFFFu;
    }

    bool encodeRecord(const LogRecord &record, uint8_t (&out)[RECORD_SIZE])
    {
        return false;
    }

    void encodeHeader(const FileHeader &header, uint8_t (&out)[HEADER_SIZE])
    {
    }

    bool setUnsignedPayload(LogRecord &record, uint64_t value, uint8_t length)
    {
        return false;
    }
}