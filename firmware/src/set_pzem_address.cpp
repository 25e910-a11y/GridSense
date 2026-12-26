// Gives one PZEM-004T its own address, so three can share one serial line.
// Phase R = 0x01, Y = 0x02, B = 0x03.
//
// Connect only ONE PZEM, with mains on its L and N terminals, then upload this.
// Put a sticker on the module after it is done.

#include <Arduino.h>

const uint8_t NEW_ADDRESS = 0x01;

const int PIN_PZEM_TX = 43;   // D6
const int PIN_PZEM_RX = 44;   // D7

uint16_t crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
    }
  }
  return crc;
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial1.begin(9600, SERIAL_8N1, PIN_PZEM_RX, PIN_PZEM_TX);

  // 0xF8 reaches the meter whatever its address is now. Register 2 holds the address.
  uint8_t request[8] = {0xF8, 0x06, 0x00, 0x02, 0x00, NEW_ADDRESS, 0, 0};
  uint16_t crc = crc16(request, 6);
  request[6] = crc & 0xFF;
  request[7] = crc >> 8;
  Serial1.write(request, 8);
  Serial1.flush();
  delay(300);

  uint8_t reply[8] = {0};
  if (Serial1.available() >= 8) Serial1.readBytes(reply, 8);
  if (reply[1] == 0x06 && reply[5] == NEW_ADDRESS) {
    Serial.printf("Done. The address is now 0x%02X\n", NEW_ADDRESS);
  } else {
    Serial.println("No good reply. Check the mains side, 5 V, GND, TX and RX.");
  }
}

void loop() {}
