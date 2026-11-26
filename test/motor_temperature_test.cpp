#include "MotorTemperatureReading.h"
#include "TorqueReadings.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void expectNear(float actual, float expected) {
    assert(fabsf(actual - expected) < 0.001f);
}

int main() {
    MotorTemperatureReading temperature;
    TorqueReadings torque;
    assert(!temperature.hasReading && !temperature.isFresh(0));

    CAN_message_t msg;
    msg.id = 0x0A2;
    msg.len = 8;
    const uint8_t payload[8] = {0x12, 0x34, 0x56, 0x78, 0x29, 0x03, 0xAB, 0xCD};
    for (unsigned i = 0; i < 8; ++i) msg.buf[i] = payload[i];
    assert(temperature.parse(msg, 100));
    expectNear(temperature.motorTemp, 80.9f);
    assert(temperature.hasReading && temperature.lastReceivedMs == 100);
    assert(temperature.isFresh(1099) && !temperature.isFresh(1100));
    assert(!torque.parse(msg, 100));
    assert(!torque.hasReading);

    // Invalid frames must preserve both the value and its timestamp.
    msg.id = 0x0A0;
    assert(!temperature.parse(msg, 200));
    msg.id = 0x0A2;
    msg.flags.extended = true;
    assert(!temperature.parse(msg, 200));
    msg.flags.extended = false;
    msg.flags.remote = true;
    assert(!temperature.parse(msg, 200));
    msg.flags.remote = false;
    for (unsigned len = 0; len <= 255; ++len) {
        if (len >= 6 && len <= 8) continue;
        msg.len = static_cast<uint8_t>(len);
        assert(!temperature.parse(msg, 200));
    }
    expectNear(temperature.motorTemp, 80.9f);
    assert(temperature.lastReceivedMs == 100);

    // Torque traffic must not keep an old temperature reading fresh.
    msg.id = 0x0AC;
    msg.len = 8;
    assert(torque.parse(msg, 1100));
    assert(!temperature.parse(msg, 1100));
    assert(torque.isFresh(1100) && !temperature.isFresh(1100));

    msg.id = 0x0A2;
    msg.buf[4] = 0x9C; msg.buf[5] = 0xFF;
    for (uint8_t len = 6; len <= 8; ++len) {
        msg.len = len;
        assert(temperature.parse(msg, 1200));
        expectNear(temperature.motorTemp, -10.0f);
    }
    msg.buf[4] = 0x00; msg.buf[5] = 0x80;
    assert(temperature.parse(msg, 1300));
    expectNear(temperature.motorTemp, -3276.8f);
    msg.buf[4] = 0xFF; msg.buf[5] = 0x7F;
    assert(temperature.parse(msg, 1400));
    expectNear(temperature.motorTemp, 3276.7f);
    msg.buf[4] = 0x00; msg.buf[5] = 0x00;
    assert(temperature.parse(msg, 1500));
    expectNear(temperature.motorTemp, 0.0f);
    assert(temperature.hasReading && temperature.isFresh(1500));
    assert(torque.lastReceivedMs == 1100);

    assert(temperature.parse(msg, UINT32_MAX - 49));
    assert(temperature.isFresh(49, 100));
    assert(!temperature.isFresh(50, 100));
    puts("Motor temperature decoder tests passed.");
}
