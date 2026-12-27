# Pin table

| Part | Part pin | ESP32 pin |
|---|---|---|
| Motor driver (left) | PWMA | D16 |
| | AIN1 | D17 |
| | AIN2 | D18 |
| Motor driver (right) | PWMB | D19 |
| | BIN1 | D23 |
| | BIN2 | D25 |
| Sonar HC-SR04 | TRIG | D14 |
| | ECHO | D27 (through resistor divider) |
| IR sensors | Left OUT | D34 |
| | Right OUT | D35 |
| Water sensor | S (signal) | D32 |
| PCA9685 | SDA | D21 |
| | SCL | D22 |

## Motors
- AO1, AO2: left motor
- BO1, BO2: right motor

## PCA9685 channels
- Channel 0: hand servo 1
- Channel 3: water sensor servo
- Channel 12: hand servo 2

## Power
- Battery (2 x 18650, 7.4V) -> switch -> buck converter (set to 5.0V)
- Buck 5V: ESP32 VIN, PCA9685 V+, sonar VCC
- Battery red: TB6612 VM
- ESP32 3V3: IR sensors, water sensor, TB6612 VCC and STBY, PCA9685 VCC
- All grounds joined

## ECHO divider
Sonar ECHO -> 220 ohm -> D27. From D27, two 220 ohm resistors in series to GND.

## Notes
- PCA9685 OE pin: leave unconnected.
- Do not connect USB and the buck to the ESP32 at the same time.
- Water sensor is on D32 (ADC1), so it keeps working if WiFi is used.
