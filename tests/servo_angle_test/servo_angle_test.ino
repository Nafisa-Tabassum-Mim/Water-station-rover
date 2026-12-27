// Servo angle test through the PCA9685.
// Serial Monitor: 115200 baud, line ending "Newline".
// Type: channel angle   (example: 3 70)
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);
const int SERVOMIN = 150;   // pulse for 0 degrees
const int SERVOMAX = 600;   // pulse for 180 degrees

void setAngle(int channel, int angle) {
  angle = constrain(angle, 0, 180);
  pwm.setPWM(channel, 0, map(angle, 0, 180, SERVOMIN, SERVOMAX));
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  Wire.begin(21, 22);
  pwm.begin();
  pwm.setPWMFreq(50);
  delay(10);
  Serial.println("Type: channel angle   (hand 1 = 0, water = 3, hand 2 = 12)");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    int channel, angle;
    if (sscanf(line.c_str(), "%d %d", &channel, &angle) == 2 &&
        channel >= 0 && channel <= 15 && angle >= 0 && angle <= 180) {
      setAngle(channel, angle);
      Serial.print("Channel "); Serial.print(channel);
      Serial.print(" -> "); Serial.print(angle); Serial.println(" degrees");
    } else {
      Serial.println("Type like this: 3 70");
    }
  }
}
