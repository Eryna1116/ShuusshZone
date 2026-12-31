// ShuusshZone: noise level monitor (Arduino Uno, no WiFi shield)
// Sends dB numbers only, never audio. One line per 500 ms over USB serial.

const int MIC = A0;
const int PIN_R = 9, PIN_G = 10, PIN_B = 11;   // R back on D9 (no shield)

const bool  COMMON_ANODE = false;  // set true if the LED stays off
const float OFFSET   = 20.0;       // calibration: adjust against a sound meter
const float AMBER_DB = 35.0;       // green below this
const float RED_DB   = 45.0;       // red at or above this

const unsigned long WINDOW_MS = 30;   // mic sample window
const unsigned long PRINT_MS  = 500;  // print interval
const unsigned long HOLD_MS   = 800;  // wait before each step down in colour

// states: 2 = red, 1 = amber, 0 = green
const char* NAMES[] = {"GREEN (quiet)", "AMBER (medium)", "RED (loud)"};

int state = 0;
unsigned long stateTime = 0;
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

// loudness swing (peak to peak) over one short window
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
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);

  // startup colour test: red, green, blue
  setColour(255, 0, 0); delay(300);
  setColour(0, 255, 0); delay(300);
  setColour(0, 0, 255); delay(300);
  setColour(0, 0, 0);

  Serial.println("ShuusshZone started.");
}

void loop() {
  // 1. read the mic
  int swing = readSwing();
  float db = toDb(swing);

  // 2. colour the sound says right now
  int desired;
  if (db >= RED_DB)        desired = 2;
  else if (db >= AMBER_DB) desired = 1;
  else                     desired = 0;

  // 3. rise instantly, step down one colour at a time after HOLD_MS
  if (desired >= state) {
    state = desired;
    stateTime = millis();
  } else if (millis() - stateTime >= HOLD_MS) {
    state = state - 1;            // red to amber, amber to green
    stateTime = millis();
  }
  showState(state);

  // 4. averages for the printed reading
  dbSum += db;
  swingSum += swing;
  dbCount++;

  // 5. regular print (bridge.py parses the DB: field)
  if (millis() - lastPrint >= PRINT_MS) {
    Serial.print("MIC swing: ");
    Serial.print(swingSum / dbCount);
    Serial.print(" | DB: ");
    Serial.print(dbSum / dbCount, 1);
    Serial.print(" | LED: ");
    Serial.println(NAMES[state]);

    dbSum = 0; swingSum = 0; dbCount = 0;
    lastPrint = millis();
  }
}
