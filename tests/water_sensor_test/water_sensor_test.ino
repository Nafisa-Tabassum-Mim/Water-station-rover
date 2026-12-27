// Water sensor raw value test. Open Serial Monitor at 115200.
// Dry reads near 0. The value should climb as more of the strips get wet.
const int WATER_PIN = 32;

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.println(analogRead(WATER_PIN));
  delay(300);
}
