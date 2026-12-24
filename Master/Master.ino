#include <Wire.h>

constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = 9;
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

// Запрос данных
bool requestData() {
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

// Команда опроса матрицы
bool scanSlave() {
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write((uint8_t)0x02);

  uint8_t error = Wire.endTransmission();
  if (error != 0) {
    Serial.print("ошибка опроса: ");
    Serial.println(error);
    return false;
  }

  // Slave успевает опросить обе строки и отключить выходы
  delay(55);
  return true;
}

// Сброс значений
void resetSlave() {
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write((uint8_t)0x01);
  if (Wire.endTransmission() != 0)
    Serial.println("ошибка сброса");
}

// Вывод байта по битам
void printBits(uint8_t value) {
  for (int8_t i = 7; i >= 0; i--)
    Serial.print((value >> i) & 0x01);
}

// Вывод отклонений и кнопок
void printData() {
  for (uint8_t i = 1; i <= 4; i++) {
    Serial.print((int16_t)data[i] - ENC_INIT);
    Serial.print(' ');
  }

  Serial.print("| ");
  printBits(data[5]);
  Serial.print(" | ");
  printBits(data[6]);
  Serial.print(" | ");
  printBits(data[7]);
  Serial.print(" | ");
  printBits(data[8]);
  Serial.println();
}

void loop() {
  if (Serial.available() && Serial.read() == 'r')
    resetSlave();

  if (scanSlave() && requestData())
    printData();

  delay(5);
}
