// ShuusshZone: noise level + presence monitor (Arduino Uno)
// RGB LED shows sound level. White LED shows motion (PIR).
// Sends dB numbers only, never audio.

const int MIC = A0;
const int PIR = 2;
const int WHITE_LED = 4;
const int PIN_R = 9, PIN_G = 10, PIN_B = 11;

const bool  COMMON_ANODE = false;
const float OFFSET   = 20.0;
const float AMBER_DB = 40.0;
const float RED_DB   = 50.0;

const unsigned long WINDOW_MS = 30;
const unsigned long PRINT_MS  = 500;
const unsigned long HOLD_MS   = 500;

const char* NAMES[] = {"GREEN (quiet)", "AMBER (medium)", "RED (loud)"};

int state = 0;
unsigned long stateTime = 0;
int lastMotion = 0;
unsigned long lastPrint = 0;
float dbSum = 0;
int dbCount = 0;
long swingSum = 0;

void setColour(int r, int g, int b) {
  if (COMMON_ANODE) { r = 255 - r; g = 255 - g; b = 255 - b; }
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void showState(int s) {
  switch (s) {
    case 2: setColour(255, 0, 0);  break;  // red
    case 1: setColour(255, 80, 0); break;  // amber
    default: setColour(0, 255, 0); break;  // green
  }
}

int readSwing() {
  int lo = 1023, hi = 0;
  unsigned long start = millis();
  while (millis() - start < WINDOW_MS) {
    int v = analogRead(MIC);
    if (v < lo) lo = v;
    if (v > hi) hi = v;
  }
  return hi - lo;
}

float toDb(int swing) {
  if (swing < 1) swing = 1;
  return 20.0 * log10(swing) + OFFSET;
}

void setup() {
  Serial.begin(9600);
  pinMode(PIR, INPUT);
  pinMode(WHITE_LED, OUTPUT);
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);

  setColour(255, 0, 0); delay(300);
  setColour(0, 255, 0); delay(300);
  setColour(0, 0, 255); delay(300);
  setColour(0, 0, 0);
  digitalWrite(WHITE_LED, HIGH); delay(300);
  digitalWrite(WHITE_LED, LOW);

  Serial.println("ShuusshZone started. PIR needs about 60 s to warm up.");
}

void loop() {
  int swing = readSwing();
  float db = toDb(swing);
  int motion = digitalRead(PIR);

  int desired;
  if (db >= RED_DB)        desired = 2;
  else if (db >= AMBER_DB) desired = 1;
  else                     desired = 0;

  if (desired >= state) {
    state = desired;
    stateTime = millis();
  } else if (millis() - stateTime >= HOLD_MS) {
    state = desired;
    stateTime = millis();
  }
  showState(state);

  digitalWrite(WHITE_LED, motion ? HIGH : LOW);

  dbSum += db;
  swingSum += swing;
  dbCount++;

  if (motion != lastMotion) {
    Serial.print("PIR changed: ");
    Serial.println(motion ? "MOTION!" : "no motion");
    lastMotion = motion;
  }

  if (millis() - lastPrint >= PRINT_MS) {
    Serial.print("MIC swing: ");
    Serial.print(swingSum / dbCount);
    Serial.print(" | DB: ");
    Serial.print(dbSum / dbCount, 1);
    Serial.print(" | LED: ");
    Serial.print(NAMES[state]);
    Serial.print(" | PIR: ");
    Serial.println(motion ? "MOTION!" : "no motion");

    dbSum = 0; swingSum = 0; dbCount = 0;
    lastPrint = millis();
  }
}
