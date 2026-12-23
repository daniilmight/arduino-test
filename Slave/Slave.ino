#include <Wire.h>

#define EXTRA_BUTTONS 1
#define TEST_STATIC_PACKET 0
#define MATRIX_ONLY 1        // опрос только шести кнопок
#define ENABLE_MATRIX_SCAN 1
#define MATRIX_ACTIVE_HIGH 1   // 1 - активный HIGH, 0 - активный LOW
#define ROW1 0
#define ROW2 1
#define KEY1 7
#define KEY2 8
#define KEY3 9

constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = EXTRA_BUTTONS ? 9 : 7;
constexpr uint8_t ENC_COUNT = 4;
constexpr uint8_t ENC_INIT = 127;
constexpr int8_t ENC_STEP = 4;
constexpr uint16_t KEY_DEBOUNCE = 20;
constexpr uint16_t KEY_LONG_PRESS = 1000;

struct KeyState {
  bool raw, stable, longPress;
  uint32_t keyTimer, pressTimer;
};
struct Encoder {
  uint8_t S1, S2, KEY;
  uint8_t value, lastState;
  int8_t accumulator;
  KeyState key;
};
// Пример назначения выводов. Заменить на реальные выводы энкодеров.
Encoder enc[ENC_COUNT] = {
  {2, 3, 4}, {5, 6, 10}, {11, 12, 13}, {A0, A1, A2}
};
const int8_t transition[16] = {0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
volatile uint8_t data[DATA_SIZE] = {0,127,127,127,127,0,0};
volatile uint8_t resetRequest = 0;

uint8_t readState(const Encoder &e) {
  return (digitalRead(e.S1) << 1) | digitalRead(e.S2);
}

void initKey(KeyState &k, bool pressed) {
  k.raw = k.stable = pressed;
  k.longPress = false;
  k.keyTimer = k.pressTimer = millis();
}

// 0 - нет события, 1 - короткое, 2 - длинное.
uint8_t updateKey(KeyState &k, bool pressed, uint32_t now) {
  if (pressed != k.raw) {
    k.raw = pressed;
    k.keyTimer = now;
  }
  if (now - k.keyTimer >= KEY_DEBOUNCE && k.stable != k.raw) {
    k.stable = k.raw;
    if (k.stable) {
      k.pressTimer = now;
      k.longPress = false;
    } else if (!k.longPress) {
      return (k.keyTimer - k.pressTimer >= KEY_LONG_PRESS) ? 2 : 1;
    }
  }
  if (k.stable && k.raw && !k.longPress && now - k.pressTimer >= KEY_LONG_PRESS) {
    k.longPress = true;
    return 2;
  }
  return 0;
}

void initEncoder(Encoder &e) {
  pinMode(e.S1, INPUT_PULLUP);
  pinMode(e.S2, INPUT_PULLUP);
  pinMode(e.KEY, INPUT_PULLUP);
  e.value = ENC_INIT;
  e.lastState = readState(e);
  e.accumulator = 0;
  initKey(e.key, digitalRead(e.KEY) == LOW);
}

void updateEncoder(Encoder &e) {
  uint8_t state = readState(e);
  if (state == e.lastState) return;
  if ((state ^ e.lastState) == 3) {
    e.accumulator = 0;
  } else {
    e.accumulator += transition[(e.lastState << 2) | state];
    if (e.accumulator >= ENC_STEP) {
      if (e.value < 255) e.value++;
      e.accumulator = 0;
    } else if (e.accumulator <= -ENC_STEP) {
      if (e.value > 0) e.value--;
      e.accumulator = 0;
    }
  }
  e.lastState = state;
}

#if EXTRA_BUTTONS
KeyState buttons[6];
void initButtons() {
#if defined(UCSR0B)
  UCSR0B = 0;  // отключение аппаратного USART
#endif
  pinMode(ROW1, INPUT); digitalWrite(ROW1, LOW);
  pinMode(ROW2, INPUT); digitalWrite(ROW2, LOW);
  // При активном HIGH нужны внешние подтяжки KEY1..KEY3 к GND.
  pinMode(KEY1, MATRIX_ACTIVE_HIGH ? INPUT : INPUT_PULLUP);
  pinMode(KEY2, MATRIX_ACTIVE_HIGH ? INPUT : INPUT_PULLUP);
  pinMode(KEY3, MATRIX_ACTIVE_HIGH ? INPUT : INPUT_PULLUP);
  for (uint8_t i = 0; i < 6; i++) initKey(buttons[i], false);
}

uint8_t readButtons() {
  uint8_t state = 0;
  const uint8_t active = MATRIX_ACTIVE_HIGH ? HIGH : LOW;

  // Первая тройка
  digitalWrite(ROW1, active);
  pinMode(ROW1, OUTPUT);
  delayMicroseconds(200);
  if (digitalRead(KEY1) == active) state |= 1 << 0;
  if (digitalRead(KEY2) == active) state |= 1 << 1;
  if (digitalRead(KEY3) == active) state |= 1 << 2;
  pinMode(ROW1, INPUT);
  digitalWrite(ROW1, LOW);

  // Вторая тройка
  digitalWrite(ROW2, active);
  pinMode(ROW2, OUTPUT);
  delayMicroseconds(200);
  if (digitalRead(KEY1) == active) state |= 1 << 3;
  if (digitalRead(KEY2) == active) state |= 1 << 4;
  if (digitalRead(KEY3) == active) state |= 1 << 5;
  pinMode(ROW2, INPUT);
  digitalWrite(ROW2, LOW);

  return state;
}
void updateButtons() {
  static uint32_t lastScan = 0;
  uint32_t now = millis();
  if (now - lastScan < 5) return;
  lastScan = now;
  uint8_t state = readButtons();
#if MATRIX_ONLY
  data[0] = state;  // текущее состояние для отладки
#endif
  for (uint8_t i = 0; i < 6; i++) {
    uint8_t event = updateKey(buttons[i], (state & (1 << i)) != 0, now);
    if (event) data[6 + event] ^= (1 << i);
  }
}
#endif

// Обработчик I2C только копирует готовые данные.
void sendData() {
  uint8_t txData[DATA_SIZE];
  for (uint8_t i = 0; i < DATA_SIZE; i++) txData[i] = data[i];
  Wire.write(txData, sizeof(txData));
}

// Сброс выполняется в loop, а не в прерывании.
void receiveData(int count) {
  while (Wire.available()) {
    if (Wire.read() == 0x01) resetRequest++;
  }
}

void resetData() {
#if !MATRIX_ONLY
  for (uint8_t i = 0; i < ENC_COUNT; i++) {
    enc[i].value = ENC_INIT;
    enc[i].accumulator = 0;
    enc[i].lastState = readState(enc[i]);
  }
#endif
  data[0] = 0;
  for (uint8_t i = 1; i <= ENC_COUNT; i++) data[i] = ENC_INIT;
  for (uint8_t i = 5; i < DATA_SIZE; i++) data[i] = 0;
}

void setup() {
#if !MATRIX_ONLY
  for (uint8_t i = 0; i < ENC_COUNT; i++) initEncoder(enc[i]);
#endif
#if EXTRA_BUTTONS && ENABLE_MATRIX_SCAN
  initButtons();
#endif
  Wire.begin(SLAVE_ADDR);
  Wire.onRequest(sendData);
  Wire.onReceive(receiveData);
}

void loop() {
#if TEST_STATIC_PACKET
  return;
#endif
  static uint8_t lastReset = 0;
  uint8_t request = resetRequest;
  if (request != lastReset) {
    resetData();
    lastReset = request;
  }
#if !MATRIX_ONLY
  uint32_t now = millis();
  for (uint8_t i = 0; i < ENC_COUNT; i++) {
    updateEncoder(enc[i]);
    data[1 + i] = enc[i].value;
    uint8_t event = updateKey(enc[i].key, digitalRead(enc[i].KEY) == LOW, now);
    if (event) data[4 + event] ^= (1 << i);
  }
#endif
#if EXTRA_BUTTONS && ENABLE_MATRIX_SCAN
  updateButtons();
#endif
}
