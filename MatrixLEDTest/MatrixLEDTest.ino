#define ROW 1
#define COL1 7
#define COL2 8
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // D0 и D9 не используются
  pinMode(0, INPUT);
  pinMode(9, INPUT);

  pinMode(ROW, INPUT);
  digitalWrite(ROW, LOW);

  pinMode(COL1, INPUT_PULLUP);
  pinMode(COL2, INPUT_PULLUP);

  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);
}

void loop() {
  // Опрос только кнопок 2 и 4
  pinMode(ROW, OUTPUT);
  delay(10);

  bool pressed = (digitalRead(COL1) == LOW) ||
                 (digitalRead(COL2) == LOW);

  pinMode(ROW, INPUT);
  digitalWrite(LED, pressed ? HIGH : LOW);
  delay(10);
}
