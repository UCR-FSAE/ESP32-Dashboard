#pragma once
#include <Arduino.h>
#include <driver/twai.h>
#include "CAN_message.h"

class ESP32_CAN {
public:
    bool begin();
    bool write(const CAN_message_t &msg);
    void printStatus();
    bool read(CAN_message_t &msg);
};
