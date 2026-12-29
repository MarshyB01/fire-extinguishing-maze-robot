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

// ==========================
// Settings
// ==========================
int MOTOR_SPEED = 80; // forward speed
int TURN_SPEED = 60; // turning speed
const int LINE_THRESHOLD = 500; // black ≥ 800

// ==========================
// Motor functions
// ==========================
void setSpeeds(int leftPWM, int rightPWM) {
  analogWrite(ENA, leftPWM);
  analogWrite(ENB, rightPWM);
}

void driveForward() {
  setSpeeds(MOTOR_SPEED, MOTOR_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void turnLeft() {
  setSpeeds(TURN_SPEED, TURN_SPEED);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight() {
  setSpeeds(TURN_SPEED, TURN_SPEED);
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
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
}

// ==========================
// Main loop
// ==========================
void loop() {
  int leftVal = analogRead(LEFT_SENSOR_PIN);
  int centerVal = analogRead(CENTER_SENSOR_PIN);
  int rightVal = analogRead(RIGHT_SENSOR_PIN);

  bool onLeft = leftVal >= LINE_THRESHOLD;
  bool onCenter = centerVal >= LINE_THRESHOLD;
  bool onRight = rightVal >= LINE_THRESHOLD;

  // If middle sensor is on black → go forward
  if (onCenter) {
    driveForward();
  }
  // If left sensor is on black → turn left
  else if (onLeft) {
    turnLeft();
  }
  // If right sensor is on black → turn right
  else if (onRight) {
    turnRight();
  }
  // If none sees black, stop (line lost)
  else {
    turnLeft();
  }
}