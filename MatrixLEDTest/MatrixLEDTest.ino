#define ROW 1
#define COL1 7
#define COL2 8
#define COL3 9
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // Три коротких вспышки только при запуске
  digitalWrite(LED, LOW);
  pinMode(LED, OUTPUT);

  for (uint8_t i = 0; i < 3; i++) {
    digitalWrite(LED, HIGH);
    delay(100);
    digitalWrite(LED, LOW);
    delay(100);
  }
  delay(500);

  // D0 оставляем входом
  pinMode(0, INPUT);

  pinMode(COL1, INPUT_PULLUP);
  pinMode(COL2, INPUT_PULLUP);
  pinMode(COL3, INPUT_PULLUP);

  // D1 постоянно удерживает строку в LOW
  digitalWrite(ROW, LOW);
  pinMode(ROW, OUTPUT);
  delay(100); // установление напряжений
}

void loop() {
  // Проверка кнопок 2, 4 и 6
  bool pressed = (digitalRead(COL1) == LOW) ||
                 (digitalRead(COL2) == LOW) ||
                 (digitalRead(COL3) == LOW);

  digitalWrite(LED, pressed ? HIGH : LOW);
  delay(10);
}
