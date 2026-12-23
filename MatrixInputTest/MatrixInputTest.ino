#define ROW1 0
#define ROW2 1
#define COL1 7
#define COL2 8
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // Входы строк
  pinMode(ROW1, INPUT_PULLUP);
  pinMode(ROW2, INPUT_PULLUP);

  // Неактивные столбцы отключены
  pinMode(COL1, INPUT);
  digitalWrite(COL1, LOW);

  pinMode(COL2, INPUT);
  digitalWrite(COL2, LOW);

  // D9 исключён
  pinMode(9, INPUT);
  digitalWrite(9, LOW);

  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);
}

uint8_t readColumn(uint8_t pin) {
  uint8_t state = 0;

  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delay(10);

  if (digitalRead(ROW1) == LOW)
    state |= 0x02;

  if (digitalRead(ROW2) == LOW)
    state |= 0x01;

  pinMode(pin, INPUT);
  delay(10);

  return state;
}

void loop() {
  // Биты 3, 2, 1, 0 соответствуют кнопкам 1, 2, 3, 4
  uint8_t state = (readColumn(COL1) << 2) | readColumn(COL2);

  digitalWrite(LED, state != 0 ? HIGH : LOW);
}
