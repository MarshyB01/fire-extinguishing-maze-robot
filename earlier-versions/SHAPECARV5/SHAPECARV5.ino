#include <Servo.h>

// ==========================
// Motor pins
// ==========================
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

// ==========================
// Line sensor pins
// ==========================
#define LEFT_SENSOR_PIN   A2
#define CENTER_SENSOR_PIN A1
#define RIGHT_SENSOR_PIN  A0

// ==========================
// Flame + servo
// ==========================
#define FLAME_PIN  A5
#define SERVO_PIN  10

// ==========================
// Tunables
// ==========================
int  MOTOR_SPEED        = 60;     // forward speed
int  TURN_SPEED         = 60;     // turn speed
int  LINE_THRESHOLD     = 500;    // black ≥ threshold
int  FLAME_THRESHOLD    = 990;    // flame “detected” when reading < this
int  HOME_POS           = 90;     // servo home position
int  WHITE_DEBOUNCE_CNT = 8;      // consecutive "all white" reads before searching

const int FLAME_STOP_MS = 2000;   // pause when flame first detected

// Servo sweep settings (during flame)
int  SWEEP_STEP_DEG     = 2;      // step size in degrees
int  SWEEP_DELAY_MS     = 8;      // delay per step

// ==========================
// Globals
// ==========================
Servo myservo;
int whiteCount = 0;

// ==========================
// Motor helpers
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
  // Forward per your shield's truth table
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
}

void turnLeft() {
  setSpeeds(TURN_SPEED, TURN_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight() {
  setSpeeds(TURN_SPEED, TURN_SPEED);
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

// ==========================
// Line helpers
// ==========================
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
  int dir = +1; // +1 up to 180, -1 down to 0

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
  // Motor pins
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);

  // Sensors
  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);
  pinMode(FLAME_PIN, INPUT);

  // Servo
  myservo.attach(SERVO_PIN);
  myservo.write(HOME_POS);
}

// ==========================
// Main loop
// ==========================
void loop() {
  // -------- Flame check first --------
  int flameValue = analogRead(FLAME_PIN);
  if (flameValue < FLAME_THRESHOLD) {
    stopMotors();
    delay(FLAME_STOP_MS);     // hard stop before sweeping
    sweepUntilFlameClears();  // block here until flame is gone
  }

  // -------- Line sensing --------
  int leftVal   = analogRead(LEFT_SENSOR_PIN);
  int centerVal = analogRead(CENTER_SENSOR_PIN);
  int rightVal  = analogRead(RIGHT_SENSOR_PIN);

  bool onLeft   = (leftVal   >= LINE_THRESHOLD);
  bool onCenter = (centerVal >= LINE_THRESHOLD);
  bool onRight  = (rightVal  >= LINE_THRESHOLD);
  bool allBlack = (onLeft && onCenter && onRight);
  bool allWhite = (!onLeft && !onCenter && !onRight);

  // Track "all white" duration for debounce
  if (!allWhite) whiteCount = 0;
  else           whiteCount++;

  // ==== NEW: handle ALL-BLACK node/intersection ====
  if (allBlack) {
    // Left-hand rule: try left first
    turnLeft();
    delay(250);                 // small commit to left
    if (seeLine()) return;

    // If left didn't stick, turn right until a line is seen
    while (!seeLine()) {
      turnRight();
      delay(5);
    }
    return;
  }

  // 1) PRIORITIZE CENTER
  if (onCenter) {
    driveForward();
    return;
  }
  // 2) Gentle corrections when center is white
  else if (onLeft) {
    turnLeft();
    delay(25);
    return;
  }

  else if (onRight) {
    turnRight();
    delay(25);
    return;
  }

  // 3) If ALL WHITE for a bit, search: left peek then spin right until line found
  if (whiteCount >= WHITE_DEBOUNCE_CNT) {
    turnLeft();
    delay(315);
    if (seeLine()) { whiteCount = 0; return; }

    while (!seeLine()) {
      turnRight();
      delay(5);
    }
    whiteCount = 0;
  }
}
