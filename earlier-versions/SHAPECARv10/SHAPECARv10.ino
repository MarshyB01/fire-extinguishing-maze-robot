#include <Servo.h>

// ==========================
// PINS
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

#define FLAME_PIN A5
#define SERVO_PIN 10

// ==========================
// OBJECTS
// ==========================
Servo sprayer;

// ==========================
// TUNING
// ==========================
// Line following
const int LINE_THRESHOLD = 500; // black ≥ 500
int MOTOR_SPEED = 60;
int CORRECT_SPEED = 45;
int TURN_SPEED = 60;
int TURN_SPEED_LEFT_SLOW = 40;

// Flame sensor (lower value = stronger/closer)
const int DETECT_THR = 80; // begin flame routine
const int EXTINGUISH_THR = 20; // close enough to extinguish

// Flame scan windows (ms). No delays used; timed with millis().
const unsigned long SCAN_LEFT_MS = 200;
const unsigned long SCAN_RIGHT_MS = 400;

// Orientation tolerance (how close to the best reading before we say "facing it")
const int ORIENT_TOL = 3;

// Left-peak window for "all white" recovery in maze (no delays)
const unsigned long MAZE_LEFT_PEEK_MS = 250;

// Servo
const int HOME_POS = 180; // sprayer up

// ==========================
// MOTOR HELPERS (no delays)
// ==========================
void setSpeeds(int leftPWM, int rightPWM) { analogWrite(ENA, leftPWM); analogWrite(ENB, rightPWM); }

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  setSpeeds(0, 0);
}

void driveForward(int pwm) {
  setSpeeds(pwm, pwm);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void driveBackward(int pwm) {
  setSpeeds(pwm, pwm);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, HIGH);
}

void turnLeft(int pwm) {
  setSpeeds(pwm, pwm);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight(int pwm) {
  setSpeeds(pwm, pwm);
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

// ==========================
// SENSORS
// ==========================
bool seeLine() {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  return (l >= LINE_THRESHOLD || c >= LINE_THRESHOLD || r >= LINE_THRESHOLD);
}

bool allWhite() {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  return (l < LINE_THRESHOLD && c < LINE_THRESHOLD && r < LINE_THRESHOLD);
}

void readLineBools(bool &onLeft, bool &onCenter, bool &onRight) {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  onLeft = (l >= LINE_THRESHOLD);
  onCenter = (c >= LINE_THRESHOLD);
  onRight = (r >= LINE_THRESHOLD);
}

// ==========================
// SERVO (okay to use delays here)
// ==========================
void extinguishSweep() {
  sprayer.write(HOME_POS);
  delay(10);
  for (int a = 180; a >= 0; a--) { sprayer.write(a); delay(5); }
  for (int a = 0; a <= 180; a++) { sprayer.write(a); delay(5); }
  sprayer.write(HOME_POS);
}

// ==========================
// STATE MACHINE
// ==========================
enum Mode {
  MODE_MAZE = 0,
  MODE_FLAME_SCAN_LEFT,
  MODE_FLAME_SCAN_RIGHT,
  MODE_FLAME_ORIENT,
  MODE_FLAME_APPROACH,
  MODE_EXTINGUISH,
  MODE_RECOVER_REVERSE
};

Mode mode = MODE_MAZE;

// Flame scan/orient state
unsigned long scanStartMs = 0;
int leftMin = 1023;
int rightMin = 1023;

// Maze "all white" left peek state
bool mazePeeking = false;
unsigned long mazePeekUntil = 0;

// ==========================
// MAZE STEP (non-blocking)
// ==========================
void mazeStep() {
  bool onLeft, onCenter, onRight;
  readLineBools(onLeft, onCenter, onRight);

  bool any = (onLeft || onCenter || onRight);
  bool allBlack = (onLeft && onCenter && onRight);

  if (allBlack) {
    // Prefer left; if not found, rotate right continuously until we see a branch
    turnLeft(TURN_SPEED_LEFT_SLOW);
    if (seeLine()) return;
    turnRight(TURN_SPEED); // let loop keep turning right until seeLine() becomes true
    return;
  }

  if (any) {
    mazePeeking = false; // cancel any pending peek
    if (onCenter) {
      driveForward(MOTOR_SPEED);
    } else if (onLeft) {
      turnLeft(CORRECT_SPEED);
    } else if (onRight) {
      turnRight(CORRECT_SPEED);
    }
  } else {
    // All white: non-blocking left peek, then rotate right until line appears
    if (!mazePeeking) {
      mazePeeking = true;
      mazePeekUntil = millis() + MAZE_LEFT_PEEK_MS;
    }
    if (mazePeeking && millis() < mazePeekUntil) {
      turnLeft(TURN_SPEED_LEFT_SLOW);
      return;
    } else {
      mazePeeking = false;
      if (!seeLine()) {
        turnRight(TURN_SPEED);
      }
    }
  }
}

// ==========================
// FLAME HANDLER (non-blocking steps)
// ==========================
void flameStep() {
  int v = analogRead(FLAME_PIN);

  switch (mode) {
    case MODE_FLAME_SCAN_LEFT:
      // Turn left and record minimum value during window
      if (millis() - scanStartMs < SCAN_LEFT_MS) {
        turnLeft(TURN_SPEED_LEFT_SLOW);
        if (v < leftMin) leftMin = v;
      } else {
        // Move to right scan
        scanStartMs = millis();
        rightMin = 1023;
        mode = MODE_FLAME_SCAN_RIGHT;
      }
      break;

    case MODE_FLAME_SCAN_RIGHT:
      // Turn right past center and record minimum
      if (millis() - scanStartMs < SCAN_RIGHT_MS) {
        turnRight(TURN_SPEED);
        if (v < rightMin) rightMin = v;
      } else {
        // Decide which side had the strongest signal
        mode = MODE_FLAME_ORIENT;
      }
      break;

    case MODE_FLAME_ORIENT: {
      // Turn toward the better (lower) of leftMin/rightMin until we're near it
      if (leftMin <= rightMin) {
        // Need to face left minimum → turn left until reading close to leftMin
        if (v <= leftMin + ORIENT_TOL) {
          mode = MODE_FLAME_APPROACH;
        } else {
          turnLeft(TURN_SPEED_LEFT_SLOW);
        }
      } else {
        // Face right minimum
        if (v <= rightMin + ORIENT_TOL) {
          mode = MODE_FLAME_APPROACH;
        } else {
          turnRight(TURN_SPEED);
        }
      }
      break;
    }

    case MODE_FLAME_APPROACH:
      // Drive forward until close enough to extinguish
      if (v <= EXTINGUISH_THR) {
        stopMotors();
        mode = MODE_EXTINGUISH;
      } else {
        driveForward(MOTOR_SPEED);
      }
      break;

    case MODE_EXTINGUISH:
      extinguishSweep(); // blocking sweep is OK
      stopMotors();
      // If we lost the line, back up until we see black again
      if (allWhite()) {
        mode = MODE_RECOVER_REVERSE;
      } else {
        mode = MODE_MAZE;
      }
      break;

    case MODE_RECOVER_REVERSE:
      // Reverse continuously until any sensor sees black
      if (seeLine()) {
        stopMotors();
        mode = MODE_MAZE;
      } else {
        driveBackward(MOTOR_SPEED);
      }
      break;

    default:
      mode = MODE_MAZE;
      break;
  }
}

// ==========================
// SETUP / LOOP
// ==========================
void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);

  pinMode(STBY, OUTPUT); digitalWrite(STBY, HIGH);

  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);

  pinMode(FLAME_PIN, INPUT);

  sprayer.attach(SERVO_PIN);
  sprayer.write(HOME_POS);

  // Optional: Serial.begin(9600);
}

void loop() {
  // If we're in maze mode and we detect a flame, start the scan
  if (mode == MODE_MAZE) {
    int fv = analogRead(FLAME_PIN);
    if (fv < DETECT_THR) {
      stopMotors();
      leftMin = 1023; rightMin = 1023;
      scanStartMs = millis();
      mode = MODE_FLAME_SCAN_LEFT;
      return; // give control to flameStep next loop
    }
  }

  // Run whichever mode we're in
  if (mode == MODE_MAZE) {
    mazeStep();
  } else {
    flameStep();
  }
}