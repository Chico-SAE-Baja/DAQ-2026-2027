#pragma once

#include <stdint.h>

namespace BajaProtocol {

    constexpr uint32_t CAN_BITRATE = 500000;

    enum NodeID : uint8_t {
        FRONT_LEFT  = 0x01,
        FRONT_RIGHT = 0x02,
        REAR_LEFT   = 0x03,
        REAR_RIGHT  = 0x04,
        CHASSIS     = 0x05,
        BENCH       = 0x0F
    };

    constexpr uint16_t ACCEL_BASE = 0x200;
    constexpr uint16_t GYRO_BASE = 0x280;
    constexpr uint16_t HEARTBEAT_BASE = 0x700;

    constexpr uint16_t accelID(uint8_t node) {
        return ACCEL_BASE + node;
    }

    constexpr uint16_t gyroID(uint8_t node) {
        return GYRO_BASE + node;
    }

    constexpr uint16_t heartbeatID(uint8_t node) {
        return HEARTBEAT_BASE + node;
    }

}