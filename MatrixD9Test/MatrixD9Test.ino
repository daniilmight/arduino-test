#define ROW 1
#define COL 9
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  // Остальные линии матрицы не используются
  pinMode(0, INPUT);
  pinMode(7, INPUT);
  pinMode(8, INPUT);

  pinMode(ROW, INPUT);
  digitalWrite(ROW, LOW);

  // D9 в покое уже считывался как LOW
  pinMode(COL, INPUT);

  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);
}

void loop() {
  // Проверка шестой кнопки активным HIGH
  digitalWrite(ROW, HIGH);
  pinMode(ROW, OUTPUT);
  delay(10);

  bool pressed = digitalRead(COL) == HIGH;

  pinMode(ROW, INPUT);
  digitalWrite(ROW, LOW);

  digitalWrite(LED, pressed ? HIGH : LOW);
  delay(10);
}
