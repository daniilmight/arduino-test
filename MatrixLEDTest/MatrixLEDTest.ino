#define ROW 1
#define COL1 7
#define COL2 8
#define COL3 9
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // Проверка светодиода
  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);

  // D0 не используем
  pinMode(0, INPUT);

  pinMode(ROW, INPUT);
  digitalWrite(ROW, LOW);

  pinMode(COL1, INPUT_PULLUP);
  pinMode(COL2, INPUT_PULLUP);
  pinMode(COL3, INPUT_PULLUP);
}

void loop() {
  // Опрос кнопок 2, 4 и 6
  digitalWrite(ROW, LOW);
  pinMode(ROW, OUTPUT);
  delay(2);

  bool pressed = (digitalRead(COL1) == LOW) ||
                 (digitalRead(COL2) == LOW) ||
                 (digitalRead(COL3) == LOW);

  pinMode(ROW, INPUT);
  digitalWrite(LED, pressed ? HIGH : LOW);
  delay(2);
}
