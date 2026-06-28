#include <SoftwareSerial.h>

const int PRESSURE_PIN = A0;
const int PIR_PIN = 2;

SoftwareSerial espSerial(10, 11); // TX=11 → 레벨컨버터 → ESP32

const int PRESSURE_THRESHOLD = 100;
const unsigned long DETECT_WINDOW_MS = 10000;
const int VALID_DETECT_COUNT = 2;
const unsigned long MOTION_HOLD_MS = 10000;
const unsigned long PRIVATIZED_MS = 1800000;

unsigned long pirTimes[10];
int pirIdx = 0;
int lastPir = LOW;
unsigned long lastValidMotion = 0;
unsigned long privatizedStart = 0;

int countRecent(unsigned long now) {
  int cnt = 0;
  for (int i = 0; i < 10; i++)
    if (pirTimes[i] != 0 && now - pirTimes[i] <= DETECT_WINDOW_MS) cnt++;
  return cnt;
}

int judge(int pVal, int pir) {
  unsigned long now = millis();
  bool pressed = pVal > PRESSURE_THRESHOLD;

  if (pir == HIGH && lastPir == LOW) {
    pirTimes[pirIdx] = now;
    pirIdx = (pirIdx + 1) % 10;
  }
  lastPir = pir;

  if (!pressed) { privatizedStart = 0; return 0; }

  if (countRecent(now) >= VALID_DETECT_COUNT) {
    lastValidMotion = now;
    privatizedStart = 0;
  }

  if (lastValidMotion != 0 && now - lastValidMotion < MOTION_HOLD_MS) return 1;

  if (privatizedStart == 0) privatizedStart = now;
  if (now - privatizedStart >= PRIVATIZED_MS) return 0;
  return 2;
}

void setup() {
  Serial.begin(9600);
  espSerial.begin(9600);
  pinMode(PIR_PIN, INPUT);
  for (int i = 0; i < 10; i++) pirTimes[i] = 0;
}

void loop() {
  int p = analogRead(PRESSURE_PIN);
  int pir = digitalRead(PIR_PIN);

  int s = judge(p, pir);
  int pr = (p > PRESSURE_THRESHOLD) ? 1 : 0;
  int mv = (s == 1) ? 1 : 0;

  espSerial.print(pr); espSerial.print(",");
  espSerial.print(mv); espSerial.print(",");
  espSerial.println(s);

  Serial.print("status="); Serial.println(s);
  delay(1000);
}