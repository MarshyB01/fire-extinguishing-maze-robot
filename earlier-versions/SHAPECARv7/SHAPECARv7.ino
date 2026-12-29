#include <Servo.h>

// ==========================
// Pins
// ==========================
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

#define LEFT_SENSOR_PIN A2
#define CENTER_SENSOR_PIN A1
#define RIGHT_SENSOR_PIN A0

// --- Flame + Servo ---
#define FLAME_PIN  A5
#define SERVO_PIN  10
const int FLAME_THRESHOLD     = 990;  // "flame present" when reading < this
const int FLAME_CHANGE_DELTA  = 5;    // trigger on any change >= this (noise buffer)
const int HOME_POS            = 90;   // servo home position
const int SWEEP_STEP_DEG      = 2;    // servo sweep step
const int SWEEP_DELAY_MS      = 8;    // servo sweep speed
Servo myservo;
int lastFlameValue = -1;              // for change detection

// ==========================
// Settings
// ==========================
int MOTOR_SPEED = 60; // forward speed
int TURN_SPEED  = 60; // turning speed
const int LINE_THRESHOLD = 500; // black ≥ 500

// Slower-but-longer left peek (search only; normal tracking unchanged)
int TURN_SPEED_LEFT_SLOW = 40;     // slower than TURN_SPEED
int LEFT_PEEK_BASE_MS    = 250;    // original peek time
int LEFT_PEEK_MS         = 250;    // will be scaled in setup()

// NEW: Fine control for corrections and spin search
int CORRECT_SPEED        = 45;     // speed for small tracking corrections
int CORRECT_MS           = 30;     // duration for each correction nudge (ms)
int SPIN_RIGHT_SPEED     = 55;     // speed while spinning right during search
int SPIN_RIGHT_STEP_MS   = 6;      // step delay per spin iteration (ms)

// ==========================
// Motor functions
// ==========================
void setSpeeds(int leftPWM, int rightPWM) {
  analogWrite(ENA, leftPWM);
  analogWrite(ENB, rightPWM);
}

void stopMotors() {
  setSpeeds(0, 0);
}

void driveForward() {
  setSpeeds(MOTOR_SPEED, MOTOR_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
}

void driveForwardFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
  delay(ms);
}

void turnLeft() { // legacy continuous turn (used rarely now)
  setSpeeds(TURN_SPEED, TURN_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnLeftFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(ms);
}

void turnRight() { // legacy continuous turn
  setSpeeds(TURN_SPEED, TURN_SPEED);
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

void turnRightFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  delay(ms);
}

// Slow left peek used in node/lost-line search so coverage stays same
void leftPeekSlow() {
  setSpeeds(TURN_SPEED_LEFT_SLOW, TURN_SPEED_LEFT_SLOW);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(LEFT_PEEK_MS);
}

bool seeLine() {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  return (l >= LINE_THRESHOLD || c >= LINE_THRESHOLD || r >= LINE_THRESHOLD);
}

// ==========================
// Flame handling: sweep until clear
// ==========================
void sweepUntilFlameClears() {
  int angle = 0;
  int dir = +1;

  // Start moving the servo immediately
  while (analogRead(FLAME_PIN) < FLAME_THRESHOLD) {
    angle += dir * SWEEP_STEP_DEG;

    if (angle >= 180) { angle = 180; dir = -1; }
    else if (angle <= 0) { angle = 0; dir = +1; }

    myservo.write(angle);
    delay(SWEEP_DELAY_MS);
  }

  // Flame cleared: return to home
  myservo.write(HOME_POS);
}

// ==========================
// Setup
// ==========================
void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);
  digitalWrite(STBY, HIGH);

  // Flame + servo
  pinMode(FLAME_PIN, INPUT);
  myservo.attach(SERVO_PIN);
  myservo.write(HOME_POS);

  // Scale the slow-peek time to compensate for reduced speed
  if (TURN_SPEED_LEFT_SLOW > 0) {
    LEFT_PEEK_MS = (int)((long)LEFT_PEEK_BASE_MS * TURN_SPEED / TURN_SPEED_LEFT_SLOW);
  }
}

// ==========================
// Main loop
// ==========================
void loop() {
  // --- Flame: instant reaction to any meaningful change OR being below threshold ---
  int flameValue = analogRead(FLAME_PIN);
  bool changed = (lastFlameValue >= 0) && (abs(flameValue - lastFlameValue) >= FLAME_CHANGE_DELTA);
  lastFlameValue = flameValue;

  if (changed || (flameValue < FLAME_THRESHOLD)) {
    stopMotors();                 // stop immediately
    sweepUntilFlameClears();      // start servo immediately; blocks until flame clears
    // then continue with maze logic
  }

  int leftVal   = analogRead(LEFT_SENSOR_PIN);
  int centerVal = analogRead(CENTER_SENSOR_PIN);
  int rightVal  = analogRead(RIGHT_SENSOR_PIN);

  bool onLeft   = leftVal   >= LINE_THRESHOLD;
  bool onCenter = centerVal >= LINE_THRESHOLD;
  bool onRight  = rightVal  >= LINE_THRESHOLD;
  bool allBlack = (onLeft && onCenter && onRight);

  if (allBlack) {
    // Left-hand rule: try a slower-but-longer left peek first
    leftPeekSlow();
    if (seeLine()) return;

    // If left didn't stick, turn right until a line is seen (step-controlled)
    while (!seeLine()) {
      turnRightFor(SPIN_RIGHT_SPEED, SPIN_RIGHT_STEP_MS);
    }
    return;
  }
  // If middle sensor is on black → go forward (you can time-limit if desired)
  else if (onCenter) {
    driveForwardFor(MOTOR_SPEED, 10); // tiny slice forward to reduce overshoot
  }
  // If left sensor is on black → small controlled nudge left
  else if (onLeft) {
    turnLeftFor(CORRECT_SPEED, CORRECT_MS);
  }
  // If right sensor is on black → small controlled nudge right
  else if (onRight) {
    turnRightFor(CORRECT_SPEED, CORRECT_MS);
  }
  // If none sees black, search: slower-longer left peek, then spin right
  else {
    leftPeekSlow();
    if (seeLine()) return;

    while (!seeLine()) {
      turnRightFor(SPIN_RIGHT_SPEED, SPIN_RIGHT_STEP_MS);
    }
    return;
  }
}
