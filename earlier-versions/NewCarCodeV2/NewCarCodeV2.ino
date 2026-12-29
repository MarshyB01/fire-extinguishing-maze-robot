
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

const int LEFT_SENSOR_PIN = A2;
const int CENTER_SENSOR_PIN = A1;
const int RIGHT_SENSOR_PIN = A0;
const int LINE_THRESHOLD = 500;

const int RIGHT_SWEEP_STEP_MS = 100;
const int RIGHT_SWEEP_STEPS = 5;

void setup() {
  pinMode(IN1, OUTPUT); 
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); 
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); 
  pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);
  analogWrite(ENA, 65);
  analogWrite(ENB, 65);
  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);
}

void loop() {
  bool onLeft = analogRead(LEFT_SENSOR_PIN) >= LINE_THRESHOLD;
  bool onCenter = analogRead(CENTER_SENSOR_PIN) >= LINE_THRESHOLD;
  bool onRight = analogRead(RIGHT_SENSOR_PIN) >= LINE_THRESHOLD;

  if ((onCenter && onLeft) || (onCenter && onRight)) {
    driveForward();
  } else if (onLeft) {
    pivotLeft();
  } else if (onRight) {
    pivotRight();
  } else {
    handleCornerManeuver();
  }
}

void handleCornerManeuver() {
  for (int i = 0; i < RIGHT_SWEEP_STEPS; i++) {
    pivotLeft();
    delay(RIGHT_SWEEP_STEP_MS);
    bool onL = analogRead(LEFT_SENSOR_PIN) >= LINE_THRESHOLD;
    bool onC = analogRead(CENTER_SENSOR_PIN) >= LINE_THRESHOLD;
    bool onR = analogRead(RIGHT_SENSOR_PIN) >= LINE_THRESHOLD;
    if (onL || onC || onR) {
      driveForward();
      delay(200);
      return;
    }
  }
  while (true) {
    bool onR = analogRead(RIGHT_SENSOR_PIN) >= LINE_THRESHOLD;
    bool onC = analogRead(CENTER_SENSOR_PIN) >= LINE_THRESHOLD;
    if (onR || onC) {
      stopMotors();
      delay(50);
      return;
    }
    pivotRight();
    delay(50);
  }
}

void driveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void pivotLeft() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void pivotRight() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotors() {
  digitalWrite(STBY, LOW);
  delay(10);
  digitalWrite(STBY, HIGH);
}
