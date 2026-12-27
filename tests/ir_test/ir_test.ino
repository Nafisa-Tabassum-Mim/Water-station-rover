// IR sensor test. Open Serial Monitor at 115200.
// Hold the sensors 1-2 cm above white paper, then above black tape.
// Note which value means black and set BLACK_LEVEL in the main code.
const int IR_L = 34;
const int IR_R = 35;

void setup() {
  Serial.begin(115200);
  pinMode(IR_L, INPUT);
  pinMode(IR_R, INPUT);
}

void loop() {
  Serial.print("L: "); Serial.print(digitalRead(IR_L));
  Serial.print("  R: "); Serial.println(digitalRead(IR_R));
  delay(200);
}
