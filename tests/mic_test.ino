const int MIC = A0;

void setup() {
  Serial.begin(9600);
  Serial.println("Mic test started. Clap or talk near the mic.");
}

void loop() {
  int lo = 1023, hi = 0;
  long sum = 0;
  int n = 0;

  unsigned long start = millis();
  while (millis() - start < 100) {   // 100 ms window
    int v = analogRead(MIC);
    if (v < lo) lo = v;
    if (v > hi) hi = v;
    sum += v;
    n++;
  }

  int swing = hi - lo;
  int avg = sum / n;

  Serial.print("RAW avg: ");
  Serial.print(avg);
  Serial.print(" | min: ");
  Serial.print(lo);
  Serial.print(" | max: ");
  Serial.print(hi);
  Serial.print(" | swing: ");
  Serial.print(swing);
  Serial.print(" | ");

  int bars = swing / 10;
  if (bars > 40) bars = 40;
  for (int i = 0; i < bars; i++) Serial.print("#");
  Serial.println();
}
