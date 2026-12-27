# Water Station Rover

A line-following rover built on an ESP32. It follows a black strip, stops at a cross line, turns right 60 degrees and uses a sonar to check for a water station. At a station, a servo lowers a water-level sensor into the water. If the water level is increasing, two hand servos move to react, then everything returns to its home position. The rover turns back 60 degrees and continues. If no station is found, it stops permanently.

## Components
- ESP32 dev board (HW-394)
- TB6612FNG motor driver and 2 DC gear motors
- 2 IR line sensors
- HC-SR04 sonar (with echo voltage divider)
- Water-level sensor
- PCA9685 16-channel servo driver and 3 SG90 servos (hand 1, hand 2, water sensor)
- 2 x 18650 battery pack, switch, buck converter set to 5.0V

## How it works
1. Both IR sensors see white: drive forward (the strip runs between the sensors).
2. One IR sees black: steer back toward the strip.
3. Both IR see black (cross line): stop, turn right 60 degrees, wait 2 s.
4. Sonar measures. Under 20 cm means a station.
5. Station found: lower the water servo, watch the water level. If it rises, move hand 1 then hand 2, wait for the water to stop, return hand 1, raise the water servo.
6. Turn left 60 degrees and drive on. No station found: stop permanently.

## Folders
- `firmware/rover_main/` - final rover code
- `tests/` - one small sketch per part (motors, IR, sonar, servos, water sensor)
- `docs/` - wiring diagram, road layout and pin table

## Wiring
See `docs/pin_table.md` and `docs/wiring_diagram.png`.

## Tuning values (top of `rover_main.ino`)
| Setting | Purpose |
|---|---|
| `SPEED`, `TURN_FAST`, `TURN_BACK` | Driving and steering speed |
| `LEFT_TRIM` | Makes the rover drive straight |
| `TURN_RIGHT_60_MS`, `TURN_LEFT_60_MS` | Time for a 60 degree turn (changes with battery level) |
| `BLACK_LEVEL` | Set to LOW if your IR modules output 0 on black |
| `OBSTACLE_CM` | Sonar distance that counts as a station |
| `WATER_RISE_MIN` | How much the water value must rise to count as increasing |
| `HAND1_HOME/WORK`, `HAND2_HOME/WORK` | Hand servo angles |

## Setup
1. Install the Arduino IDE and the ESP32 board package.
2. Install the library **Adafruit PWM Servo Driver Library**.
3. Select **ESP32 Dev Module**, open `firmware/rover_main/rover_main.ino` and upload.
4. Test each part first with the sketches in `tests/`.

## Notes
- Press the EN button on the ESP32 to restart after a permanent stop.
- Do not carry the rover while it is running: with no surface under the IR sensors, it reads black on both and starts the cross-line routine.
- `firmware/secrets.h.example` is a template for the optional Telegram leak-alert feature. Copy it to `secrets.h` (ignored by git) and never commit real tokens or passwords.
"# Water-station-rover" 
