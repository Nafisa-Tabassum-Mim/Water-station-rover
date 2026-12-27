#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

const int PWMA = 16, AIN1 = 17, AIN2 = 18;   // left motor
const int PWMB = 19, BIN1 = 23, BIN2 = 25;   // right motor
const int IR_L = 34, IR_R = 35;
const int TRIG = 14, ECHO = 27;              // sonar
const int WATER_PIN = 32;                    // water sensor signal (analog)

// ---------- Speed settings ----------
const int SPEED = 100;
const int TURN_FAST = 125;
const int TURN_BACK = 50;
const int BLACK_LEVEL = HIGH;

// ---------- Trim ----------
const int LEFT_TRIM  = 20;
const int RIGHT_TRIM = 0;

// ---------- 60 degree turns ----------
const int PIVOT_SPEED = 120;
const int TURN_RIGHT_60_MS = 450;
const int TURN_LEFT_60_MS  = 450;
const unsigned long WAIT_BEFORE_MEASURE_MS = 2000;   // wait after the right turn
const int LEAVE_BLACK_MS = 500;

// ---------- Sonar ----------
const int OBSTACLE_CM = 20;

// ---------- Servos (PCA9685) ----------
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);
const int SERVOMIN = 150;           // pulse for 0 degrees
const int SERVOMAX = 600;           // pulse for 180 degrees
const int SERVO_STEP_DELAY_MS = 5;  // smaller = faster

const int CH_HAND1 = 0;             // hand servo 1
const int CH_HAND2 = 12;            // hand servo 2
const int CH_WATER = 3;             // water sensor servo

const int HAND1_HOME = 60, HAND1_WORK = 8;    // hand 1: home -> work
const int HAND2_HOME = 70, HAND2_WORK = 40;   // hand 2: home -> work
const int WATER_HOME = 0,  WATER_DOWN = 70;   // water servo: 0 -> 70

int servoAngles[16];                // current angle of each channel

// ---------- Water check ----------
const unsigned long WATER_SETTLE_MS = 1000;         // wait after the water servo reaches its angle
const unsigned long WATER_CHECK_MS  = 1000;         // time between readings while waiting for stop
const int WATER_RISE_MIN = 10;                      // rise above the lowest value = increasing
const unsigned long WATER_DETECT_TOTAL_MS = 6000;  // watch for up to 15 seconds
const unsigned long WATER_SAMPLE_MS = 200;          // time between readings while detecting
const int WATER_STOP_MARGIN = 10;                   // must beat the highest value by this to count as still rising
const int WATER_STABLE_COUNT = 3;                   // this many checks without a new high = stopped
const unsigned long WATER_TIMEOUT_MS = 60000;       // safety limit: 60 seconds
const unsigned long HAND_GAP_MS = 1000;   // wait between hand 1 and hand 2 (1000 = 1 second)

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  void pwmSetup()  { ledcAttach(PWMA, 1000, 8); ledcAttach(PWMB, 1000, 8); }
  void pwmA(int v) { ledcWrite(PWMA, v); }
  void pwmB(int v) { ledcWrite(PWMB, v); }
#else
  void pwmSetup() {
    ledcSetup(0, 1000, 8); ledcAttachPin(PWMA, 0);
    ledcSetup(1, 1000, 8); ledcAttachPin(PWMB, 1);
  }
  void pwmA(int v) { ledcWrite(0, v); }
  void pwmB(int v) { ledcWrite(1, v); }
#endif

void leftFwd(int s)   { digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW);  pwmA(s); }
void leftBack(int s)  { digitalWrite(AIN1, LOW);  digitalWrite(AIN2, HIGH); pwmA(s); }
void rightFwd(int s)  { digitalWrite(BIN1, HIGH); digitalWrite(BIN2, LOW);  pwmB(s); }
void rightBack(int s) { digitalWrite(BIN1, LOW);  digitalWrite(BIN2, HIGH); pwmB(s); }

void forward() {
  leftFwd(SPEED - LEFT_TRIM);
  rightFwd(SPEED - RIGHT_TRIM);
}
void turnLeft()   { leftBack(TURN_BACK); rightFwd(TURN_FAST); }
void turnRight()  { rightBack(TURN_BACK); leftFwd(TURN_FAST); }
void stopMotors() {
  pwmA(0); pwmB(0);
  digitalWrite(AIN1, LOW); digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW); digitalWrite(BIN2, LOW);
}

bool isBlack(int pin) { return digitalRead(pin) == BLACK_LEVEL; }

bool bothBlack() {
  if (isBlack(IR_L) && isBlack(IR_R)) {
    delay(30);
    return isBlack(IR_L) && isBlack(IR_R);
  }
  return false;
}

// ---------- Servo ----------
void setServoAngle(int channel, int angle) {
  angle = constrain(angle, 0, 180);
  int pulse = map(angle, 0, 180, SERVOMIN, SERVOMAX);
  pwm.setPWM(channel, 0, pulse);
  servoAngles[channel] = angle;
}

// moves one degree at a time so the servo doesn't jerk
void moveServoSlowly(int channel, int target) {
  while (servoAngles[channel] != target) {
    int next = servoAngles[channel] + (target > servoAngles[channel] ? 1 : -1);
    setServoAngle(channel, next);
    delay(SERVO_STEP_DELAY_MS);
  }
}

// ---------- Water sensor ----------
int readWater() {
  long sum = 0;
  for (int i = 0; i < 16; i++) { sum += analogRead(WATER_PIN); delay(2); }
  return sum / 16;
}

// watches up to 15 s and returns true as soon as the value rises above the lowest value seen
bool waterIncreasing() {
  int lowest = readWater();
  unsigned long startTime = millis();
  Serial.print("Watching water, start value: "); Serial.println(lowest);

  while (millis() - startTime < WATER_DETECT_TOTAL_MS) {
    int cur = readWater();
    if (cur < lowest) lowest = cur;            // follow the lowest value
    Serial.print("Water: "); Serial.print(cur);
    Serial.print("  rise: "); Serial.println(cur - lowest);

    if (cur - lowest >= WATER_RISE_MIN) {
      Serial.println("WATER IS INCREASING");
      return true;                             // hands move right away
    }
    delay(WATER_SAMPLE_MS);
  }
  Serial.println("No water rise detected");
  return false;
}

// waits until the water stops increasing (or the timeout is reached)
void waitUntilWaterStops() {
  int peak = readWater();
  int stableCount = 0;
  unsigned long startTime = millis();

  while (millis() - startTime < WATER_TIMEOUT_MS) {
    delay(WATER_CHECK_MS);
    int cur = readWater();
    Serial.print("Water: "); Serial.print(cur);
    Serial.print("  peak: "); Serial.println(peak);

    if (cur >= peak + WATER_STOP_MARGIN) { peak = cur; stableCount = 0; }  // new high: still rising
    else stableCount++;                                                    // no new high

    if (stableCount >= WATER_STABLE_COUNT) {
      Serial.println("Water stopped increasing");
      return;
    }
  }
  Serial.println("Timeout: water did not stop, continuing");
}

void doWaterJob() {
  Serial.println("Water servo: down");
  moveServoSlowly(CH_WATER, WATER_DOWN);
  delay(WATER_SETTLE_MS);

  if (waterIncreasing()) {
    Serial.println("Water is increasing: hands work");
    Serial.print("Hand 1: "); Serial.print(HAND1_HOME); Serial.print(" -> "); Serial.println(HAND1_WORK);
    moveServoSlowly(CH_HAND1, HAND1_WORK);
    delay(HAND_GAP_MS);                              // wait 1 second after hand 1 arrives
    Serial.print("Hand 2: "); Serial.print(HAND2_HOME); Serial.print(" -> "); Serial.println(HAND2_WORK);
    moveServoSlowly(CH_HAND2, HAND2_WORK);

    waitUntilWaterStops();                         // wait for the water to stop

    Serial.print("Hand 1: back to "); Serial.println(HAND1_HOME);
    moveServoSlowly(CH_HAND1, HAND1_HOME);
    delay(300);
  } else {
    Serial.println("Water is NOT increasing: hands stay still");
  }

  Serial.println("Water servo: back up");
  moveServoSlowly(CH_WATER, WATER_HOME);
  delay(500);                                      // let the servo arrive
  Serial.println("Water job finished");
}

// ---------- Sonar ----------
long readCm() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long t = pulseIn(ECHO, HIGH, 30000);
  return t ? t / 58 : 999;      // 999 = no echo
}

bool obstacleAhead() {
  int count = 0;
  Serial.println("--- Sonar measuring ---");
  for (int i = 0; i < 3; i++) {
    long d = readCm();
    Serial.print("Reading "); Serial.print(i + 1); Serial.print(": ");
    if (d == 999) {
      Serial.println("NO ECHO -> no obstacle");
    } else {
      Serial.print(d);
      Serial.print(" cm -> under ");
      Serial.print(OBSTACLE_CM);
      Serial.print(" cm? ");
      Serial.println(d < OBSTACLE_CM ? "YES" : "NO");
    }
    if (d < OBSTACLE_CM) count++;
    delay(30);
  }
  Serial.print("Result: ");
  Serial.println(count >= 2 ? "OBSTACLE FOUND" : "NO OBSTACLE");
  return count >= 2;
}

// ---------- Turns ----------
void pivotRight60() {
  Serial.println("Turning right 60");
  leftFwd(PIVOT_SPEED); rightBack(PIVOT_SPEED);
  delay(TURN_RIGHT_60_MS);
  stopMotors();
}

void pivotLeft60() {
  Serial.println("Turning left 60");
  leftBack(PIVOT_SPEED); rightFwd(PIVOT_SPEED);
  delay(TURN_LEFT_60_MS);
  stopMotors();
  delay(200);
}

void stopPermanently() {
  Serial.println("No obstacle: stopped permanently");
  stopMotors();
  while (true) { delay(1000); }
}

void handleCrossLine() {
  Serial.println("Cross line found");
  stopMotors();
  delay(300);

  pivotRight60();                       // 1. turn right 60
  delay(WAIT_BEFORE_MEASURE_MS);        // 2. wait 2 seconds

  bool found = obstacleAhead();         // 3. measure with sonar

  if (found) {
    doWaterJob();                       // 4. water sensor + hand work
    pivotLeft60();                      // 5. turn left 60
    Serial.println("Walking again");
    forward();                          // 6. walk again
    delay(LEAVE_BLACK_MS);
  } else {
    stopPermanently();                  // no obstacle: stop
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);
  pinMode(IR_L, INPUT);  pinMode(IR_R, INPUT);
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  pinMode(WATER_PIN, INPUT);
  pwmSetup();
  stopMotors();

  Wire.begin(21, 22);                   // SDA = D21, SCL = D22
  pwm.begin();
  pwm.setPWMFreq(50);
  delay(10);

  // starting positions
  setServoAngle(CH_WATER, WATER_HOME);
  setServoAngle(CH_HAND1, HAND1_HOME);
  setServoAngle(CH_HAND2, HAND2_HOME);

  delay(2000);
}

void loop() {
  bool L = isBlack(IR_L);
  bool R = isBlack(IR_R);

  if (bothBlack())   handleCrossLine();
  else if (!L && !R) forward();
  else if (L && !R)  turnLeft();
  else if (!L && R)  turnRight();
}
