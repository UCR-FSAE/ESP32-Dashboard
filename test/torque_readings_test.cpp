#include "TorqueReadings.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void expectNear(float actual, float expected) {
    assert(fabsf(actual - expected) < 0.001f);
}

int main() {
    TorqueReadings torque;
    assert(!torque.hasReading);
    assert(!torque.isFresh(0));

    CAN_message_t msg;
    msg.id = 0x0AC;
    msg.len = 8;
    // 123.4 Nm requested, -56.7 Nm feedback, unrelated timer bytes.
    const uint8_t payload[8] = {0xD2, 0x04, 0xC9, 0xFD, 0xAA, 0xBB, 0xCC, 0xDD};
    for (unsigned i = 0; i < 8; ++i) msg.buf[i] = payload[i];
    assert(torque.parse(msg, 100));
    expectNear(torque.commandedTorque, 123.4f);
    expectNear(torque.torqueFeedback, -56.7f);
    assert(torque.hasReading && torque.lastReceivedMs == 100);
    assert(torque.isFresh(1099));
    assert(!torque.isFresh(1100));

    // Rejected frames must not change readings or refresh their timestamp.
    msg.id = 0x0A2;
    assert(!torque.parse(msg, 200));
    msg.id = 0x0AC;
    msg.flags.extended = true;
    assert(!torque.parse(msg, 200));
    msg.flags.extended = false;
    msg.flags.remote = true;
    assert(!torque.parse(msg, 200));
    msg.flags.remote = false;
    for (unsigned len = 0; len < 8; ++len) {
        msg.len = len;
        assert(!torque.parse(msg, 200));
    }
    msg.len = 9;
    assert(!torque.parse(msg, 200));
    msg.len = 255;
    assert(!torque.parse(msg, 200));
    assert(torque.lastReceivedMs == 100);
    expectNear(torque.commandedTorque, 123.4f);
    expectNear(torque.torqueFeedback, -56.7f);

    // Signed limits, then zero and the smallest negative value.
    msg.len = 8;
    msg.buf[0] = 0x00; msg.buf[1] = 0x80;
    msg.buf[2] = 0xFF; msg.buf[3] = 0x7F;
    assert(torque.parse(msg, 300));
    expectNear(torque.commandedTorque, -3276.8f);
    expectNear(torque.torqueFeedback, 3276.7f);
    msg.buf[0] = 0; msg.buf[1] = 0;
    msg.buf[2] = 0xFF; msg.buf[3] = 0xFF;
    assert(torque.parse(msg, 400));
    expectNear(torque.commandedTorque, 0.0f);
    expectNear(torque.torqueFeedback, -0.1f);

    // millis() rollover must not immediately invalidate a recent sample.
    assert(torque.parse(msg, UINT32_MAX - 49));
    assert(torque.isFresh(49, 100));
    assert(!torque.isFresh(50, 100));
    puts("Torque decoder tests passed.");
}
