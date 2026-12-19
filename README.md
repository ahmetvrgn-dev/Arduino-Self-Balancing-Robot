# Arduino-Based Two-Wheeled Self-Balancing Robot

![Self-Balancing Robot - Front View](images/robot-front.jpg)

An experimental two-wheeled self-balancing robot built with an **Arduino Uno**, **MPU6050 inertial sensor**, **L298N motor driver**, and low-cost geared DC motors. The project explores sensor fusion, proportional-derivative (PD) control, motor calibration, and the effect of mechanical weight distribution on balance.

## Robot Demonstration

Watch the experimental self-balancing robot in action.

[▶ Watch the Self-Balancing Robot Demo](videos/self-balancing-robot-demo.mp4)

## Project status

**Experimental prototype, not a finished commercial product.** During hands-on testing, the robot achieved short periods of unsupported balance and recovered from some small pushes. Stronger disturbances, forward drift, and long-term position holding remained unresolved. The controller in this repository was reconstructed from those experiments and modified for readability and basic fault handling. **This packaged revision has not yet been compiled in Arduino IDE or verified on the physical robot.** These results should not be interpreted as proof of robust, continuous autonomous balancing.

## Hardware

- Arduino Uno-compatible development board
- MPU6050 accelerometer and gyroscope (I2C address `0x68`)
- L298N dual H-bridge motor driver
- Two TT geared DC motors, two wheels, and a lightweight chassis
- Two 18650 Li-ion cells in series (2S) for motor power, requiring suitable pack protection and charging arrangements
- Separate regulated/controller power supply used in early prototypes
- Wiring, mounting materials, and basic prototyping components

## Prototype Design

The following images show the physical construction,
electronic components, and mechanical layout of the
two-wheeled self-balancing robot.

### Side View

![Robot Side View](images/robot-side.jpg)

### Power and Weight Distribution

![Robot Power Layout](images/robot-power-layout.jpg)

### Arduino and MPU6050 Integration

![Arduino MPU6050 Integration](images/mpu6050-arduino-closeup.jpg)

## Wiring

| Arduino Uno pin | Connected component | Suggested wire color |
| --- | --- | --- |
| A4 | MPU6050 SDA | Green |
| A5 | MPU6050 SCL | Blue |
| GND | MPU6050 GND | Black |
| 5V | MPU6050 VCC **only if the breakout board is rated for a 5V supply** | Red |
| D5 (PWM) | L298N ENA, channel OUT1/OUT2 | Yellow |
| D6 (PWM) | L298N ENB, channel OUT3/OUT4 | Yellow |
| D8, D9 | L298N IN1, IN2 | Orange |
| D10, D11 | L298N IN3, IN4 | Orange |
| GND | L298N GND (common ground) | Black |

**Final physical motor routing:** OUT1/OUT2 connects to the **right motor**, while OUT3/OUT4 connects to the **left motor**. This was changed during assembly to shorten the wiring. The supplied sketch assigns the respective PWM compensation to those final channels. **Verify both wheel directions while the wheels are off the ground before testing the robot on the floor.**

Remove the ENA and ENB enable jumpers when using PWM from the Arduino. Verify the L298N board's 5V regulator-enable jumper and power-terminal behavior against the exact module in use; never connect unverified power sources to its 5V terminal.

## Control approach

1. Read acceleration along the MPU6050's `AcY` axis, which corresponds to forward/backward tilt in this mounting orientation.
2. Read the `GyX` angular velocity signal.
3. Estimate pitch with a complementary filter:

   `pitch = 0.98 * (pitch_previous + gyro_rate * dt) + 0.02 * accelerometer_pitch`

4. Compute a PD control signal: `control = Kp * angle_error + Kd * angle_rate`.
5. Adjust motor PWM and direction to oppose forward/backward falls.

### Experimental parameters

| Parameter | Configured value | Notes |
| --- | --- | --- |
| `Kp` | `10.0` | Experimental baseline |
| `Kd` | `0.02` | Used with a derivative expressed in degrees/second |
| Left motor starting PWM | `85` | Measured with the wheel unloaded; may differ on the floor |
| Right motor starting PWM | `105` | Measured with the wheel unloaded; may differ on the floor |
| Control PWM cap | `200` | Added to each motor's compensation, then capped at 255 |
| Complementary blend | `0.98 / 0.02` | Experimental values, not independently validated tuning |

**Note:** Starting-speed compensation is not the same as a calibrated torque controller. The prototype does not measure wheel speed or distance, and mechanical changes can require retuning.

## Getting started

1. Open `src/SelfBalancingRobot/SelfBalancingRobot.ino` in the Arduino IDE.
2. Select the Arduino Uno board and the correct serial port.
3. No separate third-party library is required; the sketch uses the Arduino `Wire` library.
4. Carefully verify sensor power compatibility, shared ground, motor-channel mapping, and battery connections.
5. Test with both wheels suspended and a hand close to the power disconnect before attempting supported floor tests.
6. Use the Serial Monitor at **115200 baud** for pitch and controller diagnostics.

## Safety and limitations

- **Never** apply a 2S Li-ion pack (up to 8.4V when fully charged) or a 9V battery directly to an Arduino or ESP32 **5V pin**.
- The TP4056 is intended for **single-cell** Li-ion charging, not a 2S pack. Use suitable cell protection and charging equipment.
- Disconnect power immediately if the L298N or motors overheat, the wheels oscillate uncontrollably, or wiring becomes warm.
- Use a safe, clear test space. Sudden wheel motion and tipping are expected during controller experiments.
- I2C error handling is included, but no claim is made that the prototype meets industrial functional-safety requirements.
- Calibration, gyro drift compensation, and stable position holding need additional validation.

## Future development

- Verify and tune the packaged controller on the final chassis
- Characterize forward/reverse motor response and compensation under load
- Calibrate gyro bias and refine complementary-filter timing
- Add wheel-speed/position feedback if resources allow
- Only after balancing is stable, add an OLED face and obstacle-sensing features

## Reference documentation

- [Arduino Wire library](https://docs.arduino.cc/language-reference/funktionen/communication/wire/)
- [Arduino Wire timeout](https://docs.arduino.cc/language-reference/en/functions/communication/wire/setWireTimeout/)

## License and contributions

No license has been selected yet. Add a license file if you decide to permit reuse or modification by others.
