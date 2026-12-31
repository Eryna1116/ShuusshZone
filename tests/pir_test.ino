void setup() {
  Serial.begin(9600);
  pinMode(2, INPUT);
  pinMode(10, OUTPUT);
}

void loop() {
  int motion = digitalRead(2);
  digitalWrite(10, motion);
  Serial.println(motion ? "MOTION!" : "no motion");
  delay(200);
}
