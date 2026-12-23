#define COL1 7
#define COL2 8
#define COL3 9
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  pinMode(0, INPUT);
  pinMode(1, INPUT);

  pinMode(COL1, INPUT_PULLUP);
  pinMode(COL2, INPUT_PULLUP);
  pinMode(COL3, INPUT_PULLUP);

  digitalWrite(LED, LOW);
  pinMode(LED, OUTPUT);
  delay(500);
}

void loop() {
  // D7 = 1, D8 = 2, D9 = 4
  uint8_t state = 0;

  if (digitalRead(COL1) == LOW) state |= 1;
  if (digitalRead(COL2) == LOW) state |= 2;
  if (digitalRead(COL3) == LOW) state |= 4;

  // Длинная вспышка — начало сообщения
  digitalWrite(LED, HIGH);
  delay(700);
  digitalWrite(LED, LOW);
  delay(500);

  // Число коротких вспышек равно битовой маске
  for (uint8_t i = 0; i < state; i++) {
    digitalWrite(LED, HIGH);
    delay(150);
    digitalWrite(LED, LOW);
    delay(250);
  }

  delay(2000);
}
