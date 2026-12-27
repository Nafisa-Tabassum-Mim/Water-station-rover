// Motor test: both wheels forward 2 s, stop 1 s, backward 2 s, stop 1 s.
// Lift the car off the ground first. STBY must be wired to 3V3.
const int PWMA = 16, AIN1 = 17, AIN2 = 18;
const int PWMB = 19, BIN1 = 23, BIN2 = 25;

void setup() {
  pinMode(PWMA, OUTPUT); pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
  pinMode(PWMB, OUTPUT); pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);
}

void loop() {
  digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW); digitalWrite(PWMA, HIGH);
  digitalWrite(BIN1, HIGH); digitalWrite(BIN2, LOW); digitalWrite(PWMB, HIGH);
  delay(2000);
  digitalWrite(PWMA, LOW); digitalWrite(PWMB, LOW);
  delay(1000);
  digitalWrite(AIN1, LOW); digitalWrite(AIN2, HIGH); digitalWrite(PWMA, HIGH);
  digitalWrite(BIN1, LOW); digitalWrite(BIN2, HIGH); digitalWrite(PWMB, HIGH);
  delay(2000);
  digitalWrite(PWMA, LOW); digitalWrite(PWMB, LOW);
  delay(1000);
}
