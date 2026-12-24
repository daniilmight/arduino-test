#include <Wire.h>

#define ROW1 0
#define ROW2 1
#define COL1 7
#define COL2 8
#define COL3 9
#define MATRIX_LED 13

constexpr uint8_t SLAVE_ADDR = 0x10;
constexpr uint8_t DATA_SIZE = 9;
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
  {2, 3, 4}, {5, 6, 10}, {11, 12, A3}, {A0, A1, A2}
};

const int8_t transition[16] = {0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
volatile uint8_t data[DATA_SIZE] = {0,127,127,127,127,0,0,0,0};
volatile uint8_t resetRequest = 0;
volatile uint8_t scanRequest = 0;

struct Button {
  bool keyState, lastKeyState, longPress, keyReady;
  uint32_t keyTimer, pressTimer;
};

constexpr uint8_t MATRIX_COUNT = 6;
Button buttons[MATRIX_COUNT];
bool matrixLedEnabled = false;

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

// Настройка шести кнопок матрицы
void initButtons() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  pinMode(ROW1, INPUT);
  digitalWrite(ROW1, LOW);

  pinMode(ROW2, INPUT);
  digitalWrite(ROW2, LOW);

  pinMode(COL1, INPUT_PULLUP);
  pinMode(COL2, INPUT_PULLUP);

  pinMode(COL3, INPUT_PULLUP);
}

// Светодиод используется только если его вывод свободен
void initMatrixLED() {
  for (uint8_t i = 0; i < ENC_COUNT; i++) {
    if (enc[i].S1 == MATRIX_LED ||
        enc[i].S2 == MATRIX_LED ||
        enc[i].KEY == MATRIX_LED)
      return;
  }

  digitalWrite(MATRIX_LED, LOW);
  pinMode(MATRIX_LED, OUTPUT);
  matrixLedEnabled = true;
}

// Обработка нажатия кнопки матрицы
void updateButton(uint8_t i, bool state, uint32_t now) {
  Button &b = buttons[i];
  uint8_t mask = (1 << (MATRIX_COUNT - 1 - i));

  if (state != b.lastKeyState) {
    b.lastKeyState = state;
    b.keyTimer = now;
  }

  if (!b.keyReady) {
    if (!state && now - b.keyTimer >= KEY_DEBOUNCE) {
      b.keyState = false;
      b.longPress = false;
      b.keyReady = true;
    }
    return;
  }

  if (now - b.keyTimer >= KEY_DEBOUNCE && state != b.keyState) {
    b.keyState = state;

    if (state) {
      b.pressTimer = now;
      b.longPress = false;
    } else if (!b.longPress) {
      if (b.keyTimer - b.pressTimer >= KEY_LONG_PRESS)
        data[8] ^= mask;
      else
        data[7] ^= mask;
    }
  }

  if (b.keyState && state && !b.longPress &&
      now - b.pressTimer >= KEY_LONG_PRESS) {
    data[8] ^= mask;
    b.longPress = true;
  }
}

// Динамический опрос без delay и остановки энкодеров
void updateButtons() {
  static uint8_t lastScan = 0;
  static uint8_t phase = 0;
  static uint8_t state = 0;
  static uint32_t timer = 0;

  uint32_t now = millis();

  if (phase == 0) {
    uint8_t request = scanRequest;
    if (request == lastScan)
      return;

    lastScan = request;
    state = 0;
    phase = 1;
    timer = now;
    return;
  }

  // Дождаться завершения команды I2C
  if (phase == 1) {
    if (now - timer < 2)
      return;

    pinMode(ROW1, OUTPUT);
  }
  else {
    if (now - timer < 10)
      return;

    if (phase == 2) {
      // Кнопки 1, 3 и 5
      if (digitalRead(COL1) == LOW) state |= 0x20;
      if (digitalRead(COL2) == LOW) state |= 0x08;
      if (digitalRead(COL3) == LOW) state |= 0x02;
      pinMode(ROW1, INPUT);
    }
    else if (phase == 3) {
      pinMode(ROW2, OUTPUT);
    }
    else if (phase == 4) {
      // Кнопки 2, 4 и 6
      if (digitalRead(COL1) == LOW) state |= 0x10;
      if (digitalRead(COL2) == LOW) state |= 0x04;
      if (digitalRead(COL3) == LOW) state |= 0x01;
      pinMode(ROW2, INPUT);
    }
    else if (phase == 5) {
      // Индикация физического состояния кнопок
      if (matrixLedEnabled)
        digitalWrite(MATRIX_LED, state != 0 ? HIGH : LOW);

      // Обе строки отключены перед передачей I2C
      for (uint8_t i = 0; i < MATRIX_COUNT; i++)
        updateButton(i, (state & (1 << (MATRIX_COUNT - 1 - i))) != 0, now);

      phase = 0;
      return;
    }
  }

  phase++;
  timer = now;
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
    uint8_t cmd = Wire.read();
    if (cmd == 0x01)
      resetRequest++;
    else if (cmd == 0x02)
      scanRequest++;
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
  data[7] = 0;
  data[8] = 0;
}

void setup() {
  for (uint8_t i = 0; i < ENC_COUNT; i++)
    initEncoder(i);

  initButtons();
  initMatrixLED();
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

  updateButtons();
}
