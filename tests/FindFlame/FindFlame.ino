#include <Servo.h>

// ==========================
// PIN ASSIGNMENTS
// ==========================
// Motors
#define IN1 7     // Left motor direction pin A
#define IN2 8     // Left motor direction pin B
#define IN3 9     // Right motor direction pin A
#define IN4 11    // Right motor direction pin B
#define ENA 5     // Left motor speed control (PWM)
#define ENB 6     // Right motor speed control (PWM)
#define STBY 3    // Motor driver standby (HIGH = enable)

// Flame sensor
#define FLAME_PIN A5

// Servo for extinguishing
#define SERVO_PIN 10

// ==========================
// SETTINGS
// ==========================
// Flame sensor thresholds
// (Lower value = closer/stronger flame detection)
int detectThreshold  = 700;  // Flame detected
int closeThreshold   = 20;  // Close enough to extinguish
int releaseThreshold = 600;  // Flame gone, stop extinguishing

// Motor speeds
int seekSpeed     = 110;   // Slow spin speed when searching
int approachSpeed = 70;   // Forward speed when approaching

// Servo home position
int homePos = 180;
Servo sprayer;  // Servo object

// ==========================
// SETUP
// ==========================
void setup() {
  Serial.begin(9600); // For debugging

  // Motor pins as outputs
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT);

  // Enable motor driver
  digitalWrite(STBY, HIGH);

  // Attach servo and set it to home position
  sprayer.attach(SERVO_PIN);
  sprayer.write(homePos);

  // Flame sensor pin as input
  pinMode(FLAME_PIN, INPUT);
}

// ==========================
// MAIN LOOP
// ==========================
void loop() {
  int flameValue = analogRead(FLAME_PIN); // Read flame sensor
  Serial.print("Flame Value: ");
  Serial.println(flameValue);

  // 1. If no flame nearby → rotate to search
  if (flameValue > detectThreshold) {
    rotateLeft(seekSpeed, 80); // Turn left slowly
    stopMotors(800);
    return; // Restart loop
  }

  // 2. Flame detected but not close enough → move forward
  if (flameValue <= detectThreshold && flameValue > closeThreshold) {
    moveForward(approachSpeed, 200); // Move forward a bit
    stopMotors(100);
    return;
  }

  // 3. Close to flame → extinguish
  if (flameValue <= closeThreshold) {
    stopMotors(200);
    extinguishFire();
  }
}

// ==========================
// MOTOR CONTROL FUNCTIONS
// ==========================

// Move forward for a set time
void moveForward(int speed, int timeMS) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
  delay(timeMS);
}

// Rotate left for a set time
void rotateLeft(int speed, int timeMS) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
  delay(timeMS);
}

// Rotate right for a set time
void rotateRight(int speed, int timeMS) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
  delay(timeMS);
}

// Stop motors for a set time
void stopMotors(int timeMS) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  delay(timeMS);
}

// ==========================
// SERVO (EXTINGUISHING) FUNCTION
// ==========================
void extinguishFire() {
  while (analogRead(FLAME_PIN) < releaseThreshold) {
    // Sweep from home (180) to 0
    for (int pos = homePos; pos >= 0; pos--) {
      sprayer.write(pos);
      delay(5); // Adjust for speed
    }
    // Sweep back to home (0 to 180)
    for (int pos = 0; pos <= homePos; pos++) {
      sprayer.write(pos);
      delay(5);
    }
  }
  // Return servo to home position when done
  sprayer.write(homePos);
}
