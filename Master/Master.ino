#include <Wire.h>

#define EXTRA_BUTTONS 1
#define MATRIX_ONLY 1        // вывод только шести кнопок
#define TRACE_I2C 1  // метка перед запросом I2C
constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = EXTRA_BUTTONS ? 9 : 7;
constexpr uint8_t ENC_INIT = 127;
uint8_t data[DATA_SIZE];

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);
#endif
}

void printBits(uint8_t value) {
  for (int8_t bit = 7; bit >= 0; bit--)
    Serial.print((value >> bit) & 0x01);
}

void loop() {
  if (Serial.available() && Serial.read() == 'r') {
    Wire.beginTransmission(SLAVE_ADDR);
    Wire.write((uint8_t)0x01);
    uint8_t error = Wire.endTransmission();
    if (error) {
      Serial.print("ошибка сброса: ");
      Serial.println(error);
    }
  }

#if TRACE_I2C
  Serial.print("> ");
  Serial.flush();
#endif
  uint8_t count = Wire.requestFrom(SLAVE_ADDR, DATA_SIZE);
  uint8_t received = 0;

  while (Wire.available()) {
    uint8_t value = Wire.read();
    if (received < DATA_SIZE) data[received] = value;
    received++;
  }

  if (count != DATA_SIZE || received != DATA_SIZE) {
    Serial.print("ошибка i2c: ");
    Serial.print(received);
    Serial.print("/");
    Serial.print(DATA_SIZE);
  } else {
#if MATRIX_ONLY
    printBits(data[0]);
    Serial.print(" | ");
    printBits(data[7]);
    Serial.print(" | ");
    printBits(data[8]);
#else
    for (uint8_t i = 1; i <= 4; i++) {
      Serial.print((int16_t)data[i] - ENC_INIT);
      Serial.print(' ');
    }
    for (uint8_t i = 5; i < DATA_SIZE; i++) {
      Serial.print("| ");
      printBits(data[i]);
      Serial.print(' ');
    }
#endif
  }
#if defined(WIRE_HAS_TIMEOUT)
  if (Wire.getWireTimeoutFlag()) {
    Serial.print(" | timeout");
    Wire.clearWireTimeoutFlag();
  }
#endif
  Serial.println();
  delay(100);
}
