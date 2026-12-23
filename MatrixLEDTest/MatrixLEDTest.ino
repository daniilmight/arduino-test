#define KEY_A 0
#define KEY_B 1
#define COL1 7
#define COL2 8
#define LED 13

void setup() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  pinMode(KEY_A, INPUT_PULLUP);
  pinMode(KEY_B, INPUT_PULLUP);

  pinMode(COL1, INPUT);
  digitalWrite(COL1, LOW);

  pinMode(COL2, INPUT);
  digitalWrite(COL2, LOW);

  // D9 исключён из опроса
  pinMode(9, INPUT);
  digitalWrite(9, LOW);

  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);
  delay(1000);
  digitalWrite(LED, LOW);
}

bool readPair(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delay(10);

  bool pressed = (digitalRead(KEY_A) == LOW) ||
                 (digitalRead(KEY_B) == LOW);

  pinMode(pin, INPUT);
  delay(10);

  return pressed;
}

void loop() {
  bool pressed1 = readPair(COL1);
  bool pressed2 = readPair(COL2);

  digitalWrite(LED, (pressed1 || pressed2) ? HIGH : LOW);
}
