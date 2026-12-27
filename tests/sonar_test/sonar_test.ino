// HC-SR04 sonar test. Open Serial Monitor at 115200.
// ECHO must go through the voltage divider to D27.
const int TRIG = 14, ECHO = 27;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
}

void loop() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long t = pulseIn(ECHO, HIGH, 30000);
  if (t == 0) Serial.println("NO ECHO");
  else { Serial.print(t / 58); Serial.println(" cm"); }
  delay(200);
}
