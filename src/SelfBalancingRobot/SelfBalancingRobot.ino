#include <Wire.h>
#include <math.h>

// Seffaf Canavar - Arduino Uno + MPU6050 + L298N
// Baseline: the user-reported balancing configuration, with added I2C safeguards.
// This is an experimental balancing controller; retune after mechanical changes.

const uint8_t MPU = 0x68;
const uint8_t ENA = 5;   // OUT1/OUT2 -> RIGHT motor in the final wiring
const uint8_t ENB = 6;   // OUT3/OUT4 -> LEFT motor in the final wiring
const uint8_t IN1 = 8;
const uint8_t IN2 = 9;
const uint8_t IN3 = 10;
const uint8_t IN4 = 11;

// Last reported smoother configuration. These settings are NOT universally tuned.
float Kp = 10.0f;
float Kd = 0.02f;
const float balanceAngle = 0.0f;
const float deadband = 2.0f;
const float maxSafeAngle = 35.0f;
const int maxControlPWM = 200;
// Airborne start-threshold measurements: left ~85, right ~105.
// IMPORTANT: ENA is RIGHT and ENB is LEFT after your final wiring swap.
const int leftMinPWM = 85;
const int rightMinPWM = 105;

float pitch = 0.0f;
float lastPitch = 0.0f;
unsigned long previousTime = 0;
unsigned long lastReport = 0;
bool mpuReady = false;

void motorStop() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

bool readMPU(int16_t &ax, int16_t &ay, int16_t &az, int16_t &gx) {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  uint8_t n = Wire.requestFrom(MPU, (uint8_t)14, (uint8_t)true);
  if (n != 14 || Wire.available() < 14) return false;
  ax = (int16_t)((uint16_t)Wire.read() << 8 | (uint8_t)Wire.read());
  ay = (int16_t)((uint16_t)Wire.read() << 8 | (uint8_t)Wire.read());
  az = (int16_t)((uint16_t)Wire.read() << 8 | (uint8_t)Wire.read());
  Wire.read(); Wire.read(); // temperature
  gx = (int16_t)((uint16_t)Wire.read() << 8 | (uint8_t)Wire.read());
  Wire.read(); Wire.read(); // GyY
  Wire.read(); Wire.read(); // GyZ
  return true;
}

float accelerationPitch(int16_t ax, int16_t ay, int16_t az) {
  float x = (float)ax, y = (float)ay, z = (float)az;
  return atan2(y, sqrt(x*x + z*z)) * 180.0f / PI;
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  motorStop(); // Motor outputs OFF immediately; original shared sketch omitted pinMode.
  Serial.begin(115200);
  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);
#endif
  Wire.beginTransmission(MPU);
  Wire.write(0x6B); Wire.write(0x00); // Wake from sleep
  if (Wire.endTransmission(false) != 0) {
    Serial.println(F("MPU INIT ERROR - MOTORS STOPPED"));
    return;
  }
  delay(100);
  int16_t ax,ay,az,gx;
  if (!readMPU(ax,ay,az,gx)) {
    Serial.println(F("MPU FIRST READ ERROR - MOTORS STOPPED"));
    return;
  }
  pitch = accelerationPitch(ax,ay,az);
  lastPitch = pitch;
  previousTime = micros();
  mpuReady = true;
  Serial.println(F("SEFFAF CANAVAR - BALANCE BASELINE"));
}

void loop() {
  if (!mpuReady) { motorStop(); delay(100); return; }
  int16_t ax,ay,az,gx;
  if (!readMPU(ax,ay,az,gx)) {
    motorStop();
    if (millis() - lastReport >= 500) {
      Serial.println(F("MPU READ ERROR - MOTORS STOPPED"));
      lastReport = millis();
    }
    return;
  }

  unsigned long now = micros();
  float dt = (now - previousTime) * 0.000001f;
  previousTime = now;
  if (dt <= 0.0f || dt > 0.1f) {
    motorStop();
    pitch = accelerationPitch(ax,ay,az);
    lastPitch = pitch;
    return;
  }

  float accelAngle = accelerationPitch(ax,ay,az);
  float gyroRate = (float)gx / 131.0f;
  pitch = 0.98f * (pitch + gyroRate*dt) + 0.02f*accelAngle;
  float derivative = (pitch - lastPitch) / dt;
  lastPitch = pitch;
  float error = pitch - balanceAngle;
  float control = Kp * error + Kd * derivative;

  // If severely tipped, stop motors instead of driving blindly at full power.
  if (!isfinite(pitch) || !isfinite(control) || fabs(pitch) > maxSafeAngle || fabs(error) < deadband) {
    motorStop();
  } else {
    int basePWM = constrain((int)fabs(control), 0, maxControlPWM);
    // Hardware routing: ENA = right; ENB = left.
    int leftPWM = constrain(basePWM + leftMinPWM, 0, 255);
    int rightPWM = constrain(basePWM + rightMinPWM, 0, 255);
    if (error < 0.0f) { // Forward fall (as determined in your gyro tests)
      digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
      digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
    } else { // Backward fall
      digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
      digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
    }
    analogWrite(ENA, rightPWM);
    analogWrite(ENB, leftPWM);
  }
  if (millis() - lastReport >= 250) {
    Serial.print(F("Pitch=")); Serial.print(pitch, 2);
    Serial.print(F(" Control=")); Serial.println(control, 1);
    lastReport = millis();
  }
  delay(5); // preserved from the last reported test code
}
