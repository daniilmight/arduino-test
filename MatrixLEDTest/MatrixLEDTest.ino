#define ROW1 0
#define ROW2 1
#define COL1 7
#define COL2 8
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // D9 исключён
  pinMode(9, INPUT);

  pinMode(ROW1, INPUT);
  digitalWrite(ROW1, LOW);

  pinMode(ROW2, INPUT);
  digitalWrite(ROW2, LOW);

  pinMode(COL1, INPUT_PULLUP);
  pinMode(COL2, INPUT_PULLUP);

  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);
}

bool readRow(uint8_t row) {
  pinMode(row, OUTPUT);
  delay(10);

  bool pressed = (digitalRead(COL1) == LOW) ||
                 (digitalRead(COL2) == LOW);

  pinMode(row, INPUT);
  delay(10);

  return pressed;
}

void loop() {
  bool pressed1 = readRow(ROW1);
  bool pressed2 = readRow(ROW2);

  digitalWrite(LED, (pressed1 || pressed2) ? HIGH : LOW);
}
