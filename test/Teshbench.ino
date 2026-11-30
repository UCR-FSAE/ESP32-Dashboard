#include "mcp2515_can.h"
#include <SPI.h>

/*SAMD core*/
#ifdef ARDUINO_SAMD_VARIANT_COMPLIANCE
    #define SERIAL SerialUSB
#else
    #define SERIAL Serial
#endif

const int SPI_CS_PIN = 9;
mcp2515_can CAN(SPI_CS_PIN); // Set CS pin

void setup() {
  SERIAL.begin(115200);

  while (CAN_OK != CAN.begin(CAN_500KBPS)) {             // init can bus : baudrate = 500k
      SERIAL.println("CAN BUS Shield init fail");
      SERIAL.println(" Init CAN BUS Shield again");
      delay(100);
  }
  SERIAL.println("CAN BUS Shield init ok!");
}

uint8_t stmp[8] = {0, 10, 20, 30, 40, 0, 0, 0};

void loop() {
  // Adjust stmp to send all kinds of data.
  stmp[7]++;
  if (stmp[7] == 100) {
    stmp[7] = 0;
    stmp[6]++;

    if (stmp[6] == 100) {
      stmp[6] = 0;
      stmp[5] = stmp[6] + 1;
    }
  }

  if (stmp[3] == 200) stmp[3] = 0;
  else stmp[3]++;

  // send data:  id = 0x202, standrad frame, data len = 8, stmp: data buf
  byte sendStatus = CAN.sendMsgBuf(0x202, 0, 8, stmp);

  // Check sendStatus result
  if (sendStatus == CAN_OK) {
    Serial.println("Message sent successfully.");
  } else {
    Serial.print("Send failed with code: ");
    Serial.println(sendStatus); // 6 = Buffer full timeout, 7 = Send timeout
  }

  // 2. Check controller error register
  if (CAN.checkError() != CAN_OK) {
    Serial.print("Controller Error Flag: ");
    Serial.println(errStatus); // 5 = CAN_CTRLERROR
  }

  delay(100);                       // send data per 100ms
}