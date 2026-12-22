#include <Wire.h>

#define EXTRA_BUTTONS 0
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

void loop() {
  if (Serial.available() && Serial.read() == 'r') {
    Wire.beginTransmission(SLAVE_ADDR);
    Wire.write((uint8_t)0x01);
    Serial.print("сброс: ");
    Serial.println(Wire.endTransmission());
  }
  uint8_t count = Wire.requestFrom(SLAVE_ADDR, DATA_SIZE);
  uint8_t available = Wire.available();
  uint8_t received = 0;
  Serial.print("байт: "); Serial.print(count);
  Serial.print(" | доступно: "); Serial.print(available);
  Serial.print(" | данные: ");
  while (Wire.available()) {
    uint8_t value = Wire.read();
    if (received < DATA_SIZE) data[received] = value;
    received++;
    Serial.print(value); Serial.print(' ');
  }
  if (count != DATA_SIZE || received != DATA_SIZE) {
    Serial.print(" | ошибка i2c");
  } else {
    Serial.print(" | отклонения: ");
    for (uint8_t i = 1; i <= 4; i++) {
      Serial.print((int16_t)data[i] - ENC_INIT); Serial.print(' ');
    }
    Serial.print(" | короткие: "); Serial.print(data[5], BIN);
    Serial.print(" | длинные: "); Serial.print(data[6], BIN);
#if EXTRA_BUTTONS
    Serial.print(" | доп. короткие: "); Serial.print(data[7], BIN);
    Serial.print(" | доп. длинные: "); Serial.print(data[8], BIN);
#endif
  }
#if defined(WIRE_HAS_TIMEOUT)
  if (Wire.getWireTimeoutFlag()) {
    Serial.print(" | timeout"); Wire.clearWireTimeoutFlag();
  }
#endif
  Serial.println();
  delay(100);
}
