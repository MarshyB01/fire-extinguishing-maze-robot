#include <Servo.h>

// ----------------- Motor Pins -----------------
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

// ----------------- Line Sensors -----------------
#define LEFT_SENSOR_PIN A2
#define CENTER_SENSOR_PIN A1
#define RIGHT_SENSOR_PIN A0

// ----------------- Flame + Servo -----------------
#define FLAME_PIN A5
#define SERVO_PIN 10

// ----------------- Flame Settings -----------------
const int FLAME_THRESHOLD = 23; // close enough to extinguish (lower = closer)
const int LOCATE_FLAME = 110; // flame present / start approaching
const int FLAME_GONE = 600; // consider flame gone when reading rises above this
const int HOME_POS = 180; // servo home
const int MAX_MISSES = 5; // cycles without good flame before giving up

// ----------------- Drive Tuning -----------------
int MOTOR_SPEED = 73
;
int TURN_SPEED = 60;
const int LINE_THRESHOLD = 500; // black ≥ 500
int TURN_SPEED_LEFT_SLOW = 40;
int CORRECT_SPEED = 45;

// Flame seeking timings (servo/approach may use small delays)
const int SCAN_MS = 160;
const int STEP_MS = 140;

// ----------------- Node Counter (with cooldown) -----------------
// We only want to count a node (all-black) once, then ignore re-triggers
// for a short time to let the robot move off the node.
const uint8_t NODE_TARGET = 150;
const unsigned long NODE_COOLDOWN_MS = 900; // tune: 600–1200ms is typical
uint8_t nodeCount = 0;
bool wasAllBlack = false;
unsigned long lastNodeStamp = 0;

// ----------------- Helpers -----------------
Servo myservo;

void setSpeeds(int leftPWM, int rightPWM) {
  analogWrite(ENA, leftPWM);
  analogWrite(ENB, rightPWM);
}

void stopMotors() {
  setSpeeds(0, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void driveBackFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, HIGH);
}

void driveForwardFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void driveForwardFor(int speedPWM, int ms) {
  driveForwardFor(speedPWM);
  delay(ms);
  stopMotors();
}

void turnLeftFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRightFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

// These delays are allowed for flame scanning only
void turnLeftMS(int speedPWM, int ms) { turnLeftFor(speedPWM); delay(ms); stopMotors(); }
void turnRightMS(int speedPWM, int ms) { turnRightFor(speedPWM); delay(ms); stopMotors(); }

void leftPeekSlow() {
  setSpeeds(TURN_SPEED_LEFT_SLOW, TURN_SPEED_LEFT_SLOW);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

bool seeLine() {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  return (l >= LINE_THRESHOLD || c >= LINE_THRESHOLD || r >= LINE_THRESHOLD);
}

// ----------------- Extinguish -----------------
void sweep180Down_block3s() {
  myservo.write(180);
  delay(10);
  for (int a = 180; a >= 0; a--) { myservo.write(a); delay(5); }
  for (int a = 0; a <= 180; a++) { myservo.write(a); delay(5); }
}

void extinguishFire() {
  stopMotors();
  myservo.write(HOME_POS);

  // Sweep while flame is present (reading low)
  while (analogRead(FLAME_PIN) < FLAME_GONE) {
    sweep180Down_block3s();
    myservo.write(HOME_POS);
    delay(40);
  }

  stopMotors();
  myservo.write(HOME_POS);
}

// ----------------- Flame Orientation + Handling -----------------
void orientToFlame() {
  stopMotors();
  delay(15);

  int centerVal = analogRead(FLAME_PIN);

  turnLeftMS(TURN_SPEED, SCAN_MS);
  delay(20);
  int leftVal = analogRead(FLAME_PIN);

  turnRightMS(TURN_SPEED, SCAN_MS * 2);
  delay(20);
  int rightVal = analogRead(FLAME_PIN);

  if (leftVal <= rightVal && leftVal <= centerVal) {
    turnLeftMS(TURN_SPEED, SCAN_MS * 2);
  } else if (centerVal <= leftVal && centerVal <= rightVal) {
    turnLeftMS(TURN_SPEED, SCAN_MS);
  } // else already facing right

  stopMotors();
  delay(15);
}

void handleFlame() {
  orientToFlame();

  int misses = 0;
  while (true) {
    int v = analogRead(FLAME_PIN);

    if (v < FLAME_THRESHOLD) {
      stopMotors();
      extinguishFire();
      return; // done with flame for now
    }

    driveForwardFor(MOTOR_SPEED, STEP_MS);
    stopMotors();
    delay(10);
    orientToFlame();

    if (analogRead(FLAME_PIN) >= LOCATE_FLAME) {
      if (++misses >= MAX_MISSES) { stopMotors(); return; }
    } else {
      misses = 0;
    }
  }
}

// ----------------- Setup -----------------
void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT); digitalWrite(STBY, HIGH);

  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);

  pinMode(FLAME_PIN, INPUT);
  myservo.attach(SERVO_PIN);
  myservo.write(HOME_POS);

  Serial.begin(9600);
  Serial.println("Start");
}

// ----------------- Main Loop -----------------
void loop() {
  // ---------- Flame preemption ----------
  int flameValue = analogRead(FLAME_PIN);
  if (flameValue < LOCATE_FLAME) {
    stopMotors();
    handleFlame();
    return; // skip maze logic this cycle
  }

  // ---------- Read line sensors ----------
  int leftVal = analogRead(LEFT_SENSOR_PIN);
  int centerVal = analogRead(CENTER_SENSOR_PIN);
  int rightVal = analogRead(RIGHT_SENSOR_PIN);

  bool onLeft = leftVal >= LINE_THRESHOLD;
  bool onCenter = centerVal >= LINE_THRESHOLD;
  bool onRight = rightVal >= LINE_THRESHOLD;
  bool allBlack = (onLeft && onCenter && onRight);

  // ---------- Node counting with cooldown / debounce ----------
  unsigned long now = millis();

  // Rising-edge detection: count only when we FIRST enter all-black,
  // and only if it's been at least NODE_COOLDOWN_MS since last count.
  if (allBlack && !wasAllBlack && (now - lastNodeStamp >= NODE_COOLDOWN_MS)) {
    nodeCount++;
    lastNodeStamp = now;
    Serial.print("Node: "); Serial.println(nodeCount);
  }
  wasAllBlack = allBlack;

  // Stop after required number of nodes
  if (nodeCount >= NODE_TARGET) {
    stopMotors();
    myservo.write(HOME_POS);
    Serial.println("Target reached. Stopping.");
    while (true) { stopMotors(); } // hold position
  }

  // ---------- Maze logic ----------
  if (allBlack) {
    // Node handling (left-hand rule probe)
    leftPeekSlow();
    if (seeLine()) return;

    while (!seeLine()) {
      turnRightFor(TURN_SPEED);
    }
    return;
  }
  else if (onCenter) {
    driveForwardFor(MOTOR_SPEED);
  }
  else if (onLeft) {
    turnLeftFor(CORRECT_SPEED);
  }
  else if (onRight) {
    turnRightFor(CORRECT_SPEED);
  }
  else {
    // Lost: slow left probe, else sweep right until a line reappears
    leftPeekSlow();
    if (seeLine()) return;

    while (!seeLine()) {
      turnRightFor(TURN_SPEED);
    }
    return;
  }
}
