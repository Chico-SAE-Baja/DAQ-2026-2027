#pragma once

#include <cstdint>
#include <cstddef>

namespace LogFormat {
    // File format constants
    constexpr uint16_t FORMAT_VERSION = 1;
    constexpr size_t HEADER_SIZE = 512;
    constexpr size_t RECORD_SIZE = 32;
    constexpr size_t PAYLOAD_SIZE = 8;

    // Record types
    enum class RecordType : uint8_t {
        CAN_FRAME = 0x01, // external CAN bus frames
        LOCAL_DATA = 0x02, // internal teensy data
        DIAGNOSTIC = 0x03, // diagnostic data
        EVENT = 0x04, // events (commands from base station, button presses, EVT events)
        TIME_SYNC = 0x05, // utc time synchronization data
        METADATA = 0x06, 
        PPS_EDGE = 0x07
    };

    // Metadata identifiers
    enum class MetadataID : uint32_t {
        DRIVER_ID = 1,
        RUN_TYPE = 2,
        TEST_ID = 3,
        VEHICLE_CONFIG = 4,
        SUSPENSION_CONFIG = 5,
        TIRE_CONFIG = 6,
        CALIBRATION_ID = 7,
        OPERATOR_ID = 8
    };

    // Event identifiers
    enum class EventID : uint32_t {
        RECORDING_START = 1,
        RECORDING_STOP = 2,
        GPS_TIME_ACQUIRED = 3,
        GPS_TIME_LOST = 4,
        MANUAL_MARKER = 5,
        TEST_START = 6,
        TEST_END = 7
    };

    // Record sources and interfaces
    enum class Source : uint8_t {
        MAIN_DAQ = 0, // internal teensy data
        CAN1 = 1, // main CAN bus data
        CAN2 = 2, // alternative CAN bus data
        CAN3 = 3, // alternative CANFD bus data
        GPS = 0x10, // DAQ box GPS
        CHASSIS_IMU = 0x11 // DAQ box IMU
    };

    // File header validity flags
    enum HeaderFlags : uint16_t {
        START_UTC_VALID = 1u << 0,
        END_UTC_VALID = 1u << 1,
        INITIAL_DRIVER_VALID = 1u << 2,
        FINAL_COUNTS_VALID = 1u << 3
    };

    // Flags specific to CAN records
    enum CanFlags : uint8_t {
        CAN_EXTENDED = 1u << 0,
        CAN_REMOTE = 1u << 1
    };

    // Flags specific to time synchronization
    enum TimeFlags : uint8_t {
        UTC_VALID = 1u << 0,
        PPS_ASSOCIATED = 1u << 1
    };

    // In-memory representation of one record
    struct LogRecord {
        uint64_t timestamp_us = 0;
        uint32_t sequence = 0;
        uint32_t message_id = 0;

        uint8_t payload[PAYLOAD_SIZE] = {};
        uint8_t payload_length = 0;

        RecordType type = RecordType::EVENT;
        Source source = Source::MAIN_DAQ;

        uint8_t flags = 0;
    };

    // In-memory representation of file metadata
    struct FileHeader {
        uint16_t flags = 0;

        uint32_t session_id = 0;
        uint32_t vehicle_id = 0;

        uint64_t start_monotonic_us = 0;
        uint64_t start_utc_us = 0;
        uint64_t end_utc_us = 0;

        uint16_t initial_driver_id = 0;
        uint16_t segment_index = 0;

        char firmware_version[32] = {};
        uint32_t protocol_version = 0;

        uint64_t final_record_count = 0;
        uint64_t dropped_record_count = 0;
    };

    // CRC calculation
    uint32_t crc32(const uint8_t* data, size_t length);

    // Binary serialization
    bool encodeRecord(const LogRecord& record, uint8_t (&out)[RECORD_SIZE]);

    void encodeHeader(const FileHeader& header, uint8_t (&out)[HEADER_SIZE]);

    // Helper for encoding numeric payloads
    bool setUnsignedPayload(LogRecord& record, uint64_t value, uint8_t length = 8);
};