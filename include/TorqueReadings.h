#pragma once
#include "CAN_message.h"

// adapted/borrowed from daq's CanParser.h: 0x0AC bytes 0-1 for requested, 2-3 for actual. values are in N*m.
struct TorqueReadings {
    float commandedTorque = 0.0f;
    float torqueFeedback = 0.0f;
    bool hasReading = false;
    uint32_t lastReceivedMs = 0;

    bool parse(const CAN_message_t &msg, uint32_t nowMs) {
        if (msg.id != 0x0AC || msg.flags.extended || msg.flags.remote || msg.len != 8) {
            return false;
        }

        commandedTorque = decodeTorque(msg.buf);
        torqueFeedback = decodeTorque(msg.buf + 2);
        lastReceivedMs = nowMs;
        hasReading = true;
        return true;
    }

    bool isFresh(uint32_t nowMs, uint32_t timeoutMs = 1000) const {
        return hasReading && static_cast<uint32_t>(nowMs - lastReceivedMs) < timeoutMs;
    }

private:
    static float decodeTorque(const uint8_t *bytes) {
        const uint16_t raw = static_cast<uint16_t>(bytes[0]) |
                             (static_cast<uint16_t>(bytes[1]) << 8);
        const int32_t signedRaw = (raw & 0x8000U) ? static_cast<int32_t>(raw) - 65536 : raw;
        return signedRaw / 10.0f;
    }
};
