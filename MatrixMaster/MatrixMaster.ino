#include <Wire.h>

constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = 3;

uint8_t data[DATA_SIZE];

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);
#endif
}

bool requestData() {
  Serial.print("> ");
  Serial.flush();

  uint8_t count = Wire.requestFrom(SLAVE_ADDR, DATA_SIZE);
  uint8_t received = 0;

  while (Wire.available()) {
    uint8_t value = Wire.read();
    if (received < DATA_SIZE)
      data[received] = value;
    received++;
  }

  if (count != DATA_SIZE || received != DATA_SIZE) {
    Serial.print("ошибка i2c: ");
    Serial.print(received);
    Serial.print("/");
    Serial.println(DATA_SIZE);
    return false;
  }

  return true;
}

void resetSlave() {
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write((uint8_t)0x01);

  if (Wire.endTransmission() != 0)
    Serial.println("ошибка сброса");
}

void printBits(uint8_t value) {
  for (int8_t i = 7; i >= 0; i--)
    Serial.print((value >> i) & 0x01);
}

void printData() {
  printBits(data[0]);
  Serial.print(" | ");
  printBits(data[1]);
  Serial.print(" | ");
  printBits(data[2]);
  Serial.println();
}

void loop() {
  if (Serial.available() && Serial.read() == 'r')
    resetSlave();

  if (requestData())
    printData();

  delay(100);
}
