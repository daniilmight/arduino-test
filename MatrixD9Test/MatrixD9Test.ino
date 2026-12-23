#define ROW1 0
#define ROW2 1
#define COL  9
#define LED  13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // D7 и D8 не используются
  pinMode(7, INPUT);
  pinMode(8, INPUT);

  pinMode(ROW1, INPUT);
  digitalWrite(ROW1, LOW);

  pinMode(ROW2, INPUT);
  digitalWrite(ROW2, LOW);

  pinMode(COL, INPUT_PULLUP);

  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);
}

bool readRow(uint8_t row) {
  pinMode(row, OUTPUT);
  delay(10);

  bool pressed = (digitalRead(COL) == LOW);

  pinMode(row, INPUT);
  delay(10);

  return pressed;
}

void loop() {
  bool pressed5 = readRow(ROW1);
  bool pressed6 = readRow(ROW2);

  digitalWrite(LED, (pressed5 || pressed6) ? HIGH : LOW);
}
