#include <Wire.h>

constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = 7;
constexpr uint8_t ENC_COUNT = 4;
constexpr uint8_t ENC_INIT = 127;
constexpr int8_t ENC_STEP = 4;
constexpr uint16_t KEY_DEBOUNCE = 20;
constexpr uint16_t KEY_LONG_PRESS = 1000;

struct Encoder {
  uint8_t S1, S2, KEY;
  uint8_t value, lastState;
  int8_t accumulator;
  bool keyState, lastKeyState, longPress, keyReady;
  uint32_t keyTimer, pressTimer;
};

// Пример назначения выводов. Заменить на реальные выводы энкодеров.
Encoder enc[ENC_COUNT] = {
  {2, 3, 4}, {5, 6, 10}, {11, 12, 13}, {A0, A1, A2}
};

const int8_t transition[16] = {0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
volatile uint8_t data[DATA_SIZE] = {0,127,127,127,127,0,0};
volatile uint8_t resetRequest = 0;

// Считывание состояния энкодера
uint8_t readState(uint8_t i) {
  return (digitalRead(enc[i].S1) << 1) | digitalRead(enc[i].S2);
}

// Настройка энкодера
void initEncoder(uint8_t i) {
  Encoder &e = enc[i];

  pinMode(e.S1, INPUT_PULLUP);
  pinMode(e.S2, INPUT_PULLUP);
  pinMode(e.KEY, INPUT_PULLUP);

  e.value = ENC_INIT;
  e.lastState = readState(i);
  e.accumulator = 0;
  e.keyState = digitalRead(e.KEY) == LOW;
  e.lastKeyState = e.keyState;
  e.longPress = false;
  e.keyReady = false;
  e.keyTimer = millis();
  e.pressTimer = e.keyTimer;
}

// Опрос энкодера
void updateEncoder(uint8_t i) {
  Encoder &e = enc[i];
  uint8_t state = readState(i);

  if (state == e.lastState)
    return;

  if ((state ^ e.lastState) == 3) {
    e.accumulator = 0;
  } else {
    e.accumulator += transition[(e.lastState << 2) | state];

    if (e.accumulator >= ENC_STEP) {
      if (e.value < 255)
        e.value++;
      e.accumulator = 0;
    } else if (e.accumulator <= -ENC_STEP) {
      if (e.value > 0)
        e.value--;
      e.accumulator = 0;
    }
  }

  e.lastState = state;
  data[1 + i] = e.value;
}

// Опрос кнопки энкодера
void updateKey(uint8_t i) {
  Encoder &e = enc[i];
  bool state = digitalRead(e.KEY) == LOW;
  uint32_t now = millis();

  if (state != e.lastKeyState) {
    e.lastKeyState = state;
    e.keyTimer = now;
  }

  // При запуске ждём устойчивого отпускания кнопки
  if (!e.keyReady) {
    if (!state && now - e.keyTimer >= KEY_DEBOUNCE) {
      e.keyState = false;
      e.longPress = false;
      e.keyReady = true;
    }
    return;
  }

  // Проверка антидребезга
  if (now - e.keyTimer >= KEY_DEBOUNCE && state != e.keyState) {
    e.keyState = state;

    if (state) {
      e.pressTimer = now;
      e.longPress = false;
    } else if (!e.longPress) {
      if (e.keyTimer - e.pressTimer >= KEY_LONG_PRESS)
        data[6] ^= (1 << i);
      else
        data[5] ^= (1 << i);
    }
  }

  // Длинное нажатие фиксируется один раз
  if (e.keyState && state && !e.longPress &&
      now - e.pressTimer >= KEY_LONG_PRESS) {
    data[6] ^= (1 << i);
    e.longPress = true;
  }
}

// Отправка пакета I2C
void sendData() {
  uint8_t txData[DATA_SIZE];

  for (uint8_t i = 0; i < DATA_SIZE; i++)
    txData[i] = data[i];

  Wire.write(txData, sizeof(txData));
}

// Приём команды сброса
void receiveData(int count) {
  while (Wire.available()) {
    if (Wire.read() == 0x01)
      resetRequest++;
  }
}

// Сброс значений
void resetData() {
  data[0] = 0;

  for (uint8_t i = 0; i < ENC_COUNT; i++) {
    enc[i].value = ENC_INIT;
    enc[i].accumulator = 0;
    enc[i].lastState = readState(i);
    data[1 + i] = ENC_INIT;
  }

  data[5] = 0;
  data[6] = 0;
}

void setup() {
  for (uint8_t i = 0; i < ENC_COUNT; i++)
    initEncoder(i);

  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(sendData);
  Wire.onReceive(receiveData);
}

void loop() {
  static uint8_t lastReset = 0;
  uint8_t request = resetRequest;

  if (request != lastReset) {
    resetData();
    lastReset = request;
  }

  for (uint8_t i = 0; i < ENC_COUNT; i++) {
    updateEncoder(i);
    updateKey(i);
  }
}
