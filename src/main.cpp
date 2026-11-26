#include <Arduino.h>
#include "ESP32_CAN.h"
#include "TorqueReadings.h"
#include "MotorTemperatureReading.h"

ESP32_CAN Can;
TorqueReadings torque;
MotorTemperatureReading motorTemperature;

void setup() {
    Serial.begin(9600);

    if (!Can.begin()) {
        Serial.println("CAN init failed!");
        while (true) {
            delay(1000);
        }
    }
}

void loop() {
    CAN_message_t msg;
    // bound reading batches to run on a busy bus.
    for (unsigned count = 0; count < 64 && Can.read(msg); ++count) {
        const uint32_t receivedMs = millis();
        torque.parse(msg, receivedMs);
        motorTemperature.parse(msg, receivedMs);
    }
    static uint32_t lastPrintMs = 0;
    const uint32_t nowMs = millis();
    if (static_cast<uint32_t>(nowMs - lastPrintMs) >= 100) {
        lastPrintMs = nowMs;
        if (!torque.hasReading) {
            Serial.println("Torque: waiting for reading");
        } else if (!torque.isFresh(nowMs)) {
      //NOTE potentially remove for actual dash, might be useful to know now for debugging 
            Serial.println("Torque: no reading for at least 1 second");
        } else {
            Serial.printf("Requested: %.1f Nm | Actual: %.1f Nm\n", torque.commandedTorque, torque.torqueFeedback);
        }
        if (!motorTemperature.hasReading) {
            Serial.println("Motor temp: waiting for reading");
        } else if (!motorTemperature.isFresh(nowMs)) {
      //NOTE potentially remove for actual dash, might be useful to know now for debugging 
            Serial.println("Motor temp: no reading for at least 1 second");
        } else {
            Serial.printf("Motor temp: %.1f C\n", motorTemperature.motorTemp);
        }
    }
    delay(1);
}
