#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

// === Line Tracking Sensor Pins ===
#define LEFT_SENSOR A2
#define MID_SENSOR A1
#define RIGHT_SENSOR A0

// === Line Sensor Threshold ===
#define THRESHOLD 650 // Adjust as needed

void setup() {
  // Motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT);
  
  // Sensor pins
  pinMode(LEFT_SENSOR, INPUT);
  pinMode(MID_SENSOR, INPUT);
  pinMode(RIGHT_SENSOR, INPUT);

  // Enable motors
  digitalWrite(STBY, HIGH);
  analogWrite(ENA,60 );  
  analogWrite(ENB, 60);

  Serial.begin(9600);
}

void loop() {
  // Read line sensor values
  int left = analogRead(LEFT_SENSOR);
  int middle = analogRead(MID_SENSOR);
  int right = analogRead(RIGHT_SENSOR);

  // Debug prints
  Serial.print("L: "); Serial.print(left);
  Serial.print(" M: "); Serial.print(middle);
  Serial.print(" R: "); Serial.println(right);

  // --- Basic Line Following Logic ---
  if (middle > THRESHOLD && left < THRESHOLD && right < THRESHOLD) {
    moveForward();
  } else if (left > THRESHOLD) {
    turnLeft();
  } else if (right > THRESHOLD) {
    turnRight();
  } else {
    stopMotors();
  }

  delay(100); // Stabilize reading
}

// === Motor Control Functions ===

void moveForward() {
  // Left motor forward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  // Right motor forward
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void turnLeft() {
  // Left motor stop or reverse
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  // Right motor forward
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  // Left motor forward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  // Right motor stop or reverse
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}