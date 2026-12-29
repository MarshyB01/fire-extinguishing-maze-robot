// ==========================
// MAZE + SIMPLE FLAME STOP
// (No servo, no extinguish/search pattern)
// ==========================

// -------- Pins (match your shield) --------
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

#define LEFT_SENSOR_PIN   A2
#define CENTER_SENSOR_PIN A1
#define RIGHT_SENSOR_PIN  A0

#define FLAME_PIN A5

// -------- Line / maze tuning --------
int MOTOR_SPEED = 60;
int CORRECT_SPEED = 45;
int CORRECT_MS = 30;
int TURN_SPEED_LEFT_SLOW = 40;
int SPIN_RIGHT_SPEED = 55;
int SPIN_RIGHT_STEP_MS = 6;
const int LINE_THRESHOLD = 500;   // black ≥ 500

// -------- Flame detect (lower value = stronger) --------
int detectThreshold = 800;        // stop when analogRead(FLAME_PIN) <= this

// -------- Periodic flame check --------
const unsigned long FIRE_SEARCH_INTERVAL_MS = 5000; // every 5s
unsigned long lastSearchMs = 0;

// -------- Motor helpers --------
void setSpeeds(int leftPWM, int rightPWM) {
  analogWrite(ENA, leftPWM);
  analogWrite(ENB, rightPWM);
}
void stopMotors(int holdMS = 0) {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  setSpeeds(0, 0);
  if (holdMS > 0) delay(holdMS);
}
void driveForwardFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);   digitalWrite(IN4, LOW);
  delay(ms);
}
void turnLeftFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH);  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);  digitalWrite(IN4, LOW);
  delay(ms);
}
void turnRightFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW);   digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);   digitalWrite(IN4, HIGH);
  delay(ms);
}
void leftPeekSlow() { turnLeftFor(TURN_SPEED_LEFT_SLOW, 250); }

// -------- Line sensors --------
bool readLine(bool &onLeft, bool &onCenter, bool &onRight) {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  onLeft   = (l >= LINE_THRESHOLD);
  onCenter = (c >= LINE_THRESHOLD);
  onRight  = (r >= LINE_THRESHOLD);
  return (onLeft || onCenter || onRight);
}
bool seeLine() { bool L,C,R; return readLine(L,C,R); }

// -------- Maze step (left-hand rule) --------
void mazeStep() {
  bool onLeft, onCenter, onRight;
  bool any = readLine(onLeft, onCenter, onRight);
  bool allBlack = (onLeft && onCenter && onRight);

  if (allBlack) {
    // Node/corner: try left first, else rotate right to find a branch
    leftPeekSlow();
    if (seeLine()) return;
    while (!seeLine()) turnRightFor(SPIN_RIGHT_SPEED, SPIN_RIGHT_STEP_MS);
    return;
  }

  if (any) {
    if (onCenter) {
      driveForwardFor(MOTOR_SPEED, 10);
    } else if (onLeft) {
      turnLeftFor(CORRECT_SPEED, CORRECT_MS);
    } else if (onRight) {
      turnRightFor(CORRECT_SPEED, CORRECT_MS);
    }
  } else {
    // All white: short left peek, then rotate right until line is found
    leftPeekSlow();
    if (seeLine()) return;
    while (!seeLine()) turnRightFor(SPIN_RIGHT_SPEED, SPIN_RIGHT_STEP_MS);
  }
}

// -------- Setup / Loop --------
void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT); digitalWrite(STBY, HIGH);

  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);

  pinMode(FLAME_PIN, INPUT);

  lastSearchMs = millis();

  // Optional: Serial.begin(9600);
}

void loop() {
  // 1) Maze solver (default)
  mazeStep();

  // 2) Every 5 seconds: quick flame check; if detected, STOP and hold until clear
  if (millis() - lastSearchMs >= FIRE_SEARCH_INTERVAL_MS) {
    stopMotors(80);                       // settle before reading sensor
    int v = analogRead(FLAME_PIN);
    if (v <= detectThreshold) {
      // Hold stopped while flame is present
      while (analogRead(FLAME_PIN) <= detectThreshold) {
        stopMotors();
        delay(20);
      }
    }
    lastSearchMs = millis();              // schedule next check
  }
}
