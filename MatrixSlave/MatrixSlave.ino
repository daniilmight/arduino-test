#include <Wire.h>

#define KEY_A 0
#define KEY_B 1
#define COL1  7
#define COL2  8
#define COL3  9

constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = 3;
constexpr uint16_t KEY_DEBOUNCE = 20;
constexpr uint16_t KEY_LONG_PRESS = 1000;

struct Button {
  bool state;
  bool lastState;
  bool ready;
  bool longPress;
  uint32_t keyTimer;
  uint32_t pressTimer;
};

Button keys[6];
volatile uint8_t data[DATA_SIZE] = {0, 0, 0};
volatile uint8_t resetRequest = 0;
volatile uint8_t scanRequest = 0;

// Настройка входов и управляющих выводов
void initButtons() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  pinMode(KEY_A, INPUT_PULLUP);
  pinMode(KEY_B, INPUT_PULLUP);

  pinMode(COL1, INPUT);
  pinMode(COL2, INPUT);
  pinMode(COL3, INPUT);

  digitalWrite(COL1, LOW);
  digitalWrite(COL2, LOW);
  digitalWrite(COL3, LOW);
}

// Опрос одной пары кнопок
uint8_t readPair(uint8_t pin, uint8_t bit) {
  uint8_t state = 0;

  // Активный вывод замыкается на землю
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delay(2);

  if (digitalRead(KEY_A) == LOW)
    state |= (1 << bit);

  if (digitalRead(KEY_B) == LOW)
    state |= (1 << (bit - 1));

  // Неактивный вывод находится в высокоимпедансном состоянии
  pinMode(pin, INPUT);
  delay(2);

  return state;
}

// Опрос шести кнопок слева направо
uint8_t readButtons() {
  uint8_t state = 0;

  state |= readPair(COL1, 5);
  state |= readPair(COL2, 3);
  state |= readPair(COL3, 1);

  return state;
}

// Обработка коротких и длинных нажатий
void updateKey(uint8_t i, bool state, uint32_t now) {
  Button &k = keys[i];
  uint8_t mask = (1 << (5 - i));

  if (state != k.lastState) {
    k.lastState = state;
    k.keyTimer = now;
  }

  // При запуске ожидаем отпускания кнопки
  if (!k.ready) {
    if (!state && now - k.keyTimer >= KEY_DEBOUNCE) {
      k.state = false;
      k.ready = true;
      k.longPress = false;
    }
    return;
  }

  if (now - k.keyTimer >= KEY_DEBOUNCE && state != k.state) {
    k.state = state;

    if (state) {
      k.pressTimer = now;
      k.longPress = false;
    } else if (!k.longPress) {
      if (k.keyTimer - k.pressTimer >= KEY_LONG_PRESS)
        data[2] ^= mask;
      else
        data[1] ^= mask;
    }
  }

  if (k.state && state && !k.longPress &&
      now - k.pressTimer >= KEY_LONG_PRESS) {
    data[2] ^= mask;
    k.longPress = true;
  }
}

// Отправка пакета мастеру
void sendData() {
  uint8_t txData[DATA_SIZE];

  for (uint8_t i = 0; i < DATA_SIZE; i++)
    txData[i] = data[i];

  Wire.write(txData, sizeof(txData));
}

// Приём команды от мастера
void receiveData(int count) {
  while (Wire.available()) {
    uint8_t cmd = Wire.read();
    if (cmd == 0x01)
      resetRequest++;
    else if (cmd == 0x02)
      scanRequest++;
  }
}

void setup() {
  initButtons();

  uint32_t now = millis();
  for (uint8_t i = 0; i < 6; i++)
    keys[i].keyTimer = now;

  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(sendData);
  Wire.onReceive(receiveData);
}

void loop() {
  static uint8_t lastReset = 0;
  uint8_t request = resetRequest;

  if (request != lastReset) {
    data[1] = 0;
    data[2] = 0;
    lastReset = request;
  }

  // Опрос выполняется только по отдельной команде
  static uint8_t lastScan = 0;
  uint8_t scan = scanRequest;
  if (scan == lastScan)
    return;

  lastScan = scan;
  delay(2); // дождаться завершения обмена I2C

  uint8_t state = readButtons();
  data[0] = state;
  uint32_t now = millis();

  for (uint8_t i = 0; i < 6; i++)
    updateKey(i, (state & (1 << (5 - i))) != 0, now);
}
