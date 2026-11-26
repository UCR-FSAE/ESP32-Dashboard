#pragma once
#include "CAN_message.h"

// adapted/borrowed from daq's CanParser.h: 0x0A2, bytes 4-5, in degrees celsius
struct MotorTemperatureReading {
    float motorTemp = 0.0f;
    bool hasReading = false;
    uint32_t lastReceivedMs = 0;

    bool parse(const CAN_message_t &msg, uint32_t nowMs) {
        if (msg.id != 0x0A2 || msg.flags.extended || msg.flags.remote ||
            msg.len < 6 || msg.len > 8) {
            return false;
        }

        motorTemp = decodeTemp(msg.buf + 4);
        lastReceivedMs = nowMs;
        hasReading = true;
        return true;
    }

    bool isFresh(uint32_t nowMs, uint32_t timeoutMs = 1000) const {
        return hasReading && static_cast<uint32_t>(nowMs - lastReceivedMs) < timeoutMs;
    }

private:
    static float decodeTemp(const uint8_t *bytes) {
        const uint16_t raw = static_cast<uint16_t>(bytes[0]) |
                             (static_cast<uint16_t>(bytes[1]) << 8);
        const int32_t signedRaw = (raw & 0x8000U) ? static_cast<int32_t>(raw) - 65536 : raw;
        return signedRaw / 10.0f;
    }
};
