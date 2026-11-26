#pragma once
#include <stdint.h>

struct CAN_message_t {
    uint32_t id = 0;
    uint8_t len = 0;
    uint8_t buf[8] = {};
    struct {
        bool extended = false;
        bool remote = false;
    } flags;
};
