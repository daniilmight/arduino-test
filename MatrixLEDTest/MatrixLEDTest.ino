#define KEY_A 0
#define KEY_B 1
#define COL1  7
#define COL2  8
#define COL3  9
#define LED   13

void initButtons() {
#if defined(UCSR0B)
  UCSR0B = 0;
#endif

  pinMode(KEY_A, INPUT_PULLUP);
  pinMode(KEY_B, INPUT_PULLUP);

  pinMode(COL1, INPUT);
  pinMode(COL2, INPUT);
  pinMode(COL3, INPUT);

  digitalWrite(COL1, LOW);
  digitalWrite(COL2, LOW);
  digitalWrite(COL3, LOW);
}

bool readPair(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delay(2);

  bool pressed = (digitalRead(KEY_A) == LOW) ||
                 (digitalRead(KEY_B) == LOW);

  pinMode(pin, INPUT);
  delay(2);

  return pressed;
}

void setup() {
  initButtons();
  digitalWrite(LED, LOW);
  pinMode(LED, OUTPUT);
}

void loop() {
  bool pressed1 = readPair(COL1);
  bool pressed2 = readPair(COL2);
  bool pressed3 = readPair(COL3);

  digitalWrite(LED, (pressed1 || pressed2 || pressed3) ? HIGH : LOW);
}
