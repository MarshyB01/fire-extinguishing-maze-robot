#include <Servo.h>


#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

#define LEFT_SENSOR_PIN  A2
#define CENTER_SENSOR_PIN A1
#define RIGHT_SENSOR_PIN A0

#define FLAME_PIN  A5
#define SERVO_PIN  10
const int FLAME_THRESHOLD = 20;   // "flame present" when reading < this
const int HOME_POS        = 180;   // servo home position
Servo myservo;


int MOTOR_SPEED = 60;              // forward speed
int TURN_SPEED  = 60;              // turning speed
const int LINE_THRESHOLD = 500;    // black ≥ 500

int TURN_SPEED_LEFT_SLOW = 40;     // slower than TURN_SPEED

// Fine control for corrections and spin search
int CORRECT_SPEED        = 45;     // speed for small tracking corrections
int CORRECT_MS           = 30;     // duration for each correction nudge (ms)
int SPIN_RIGHT_SPEED     = 55;     // speed while spinning right during search
int SPIN_RIGHT_STEP_MS   = 6;      // step delay per spin iteration (ms)


void setSpeeds(int leftPWM, int rightPWM) {
  analogWrite(ENA, leftPWM);
  analogWrite(ENB, rightPWM);
}

void stopMotors() {
  setSpeeds(0, 0);
}

void driveForwardFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  
  digitalWrite(IN4, LOW);
  delay(ms);
}

void turnLeftFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); 
  digitalWrite(IN4, LOW);
  delay(ms);
}

void turnRightFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW);  
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  
  digitalWrite(IN4, HIGH);
  delay(ms);
}

// Slow left peek used in node/lost-line search so coverage stays same
void leftPeekSlow() {
  setSpeeds(TURN_SPEED_LEFT_SLOW, TURN_SPEED_LEFT_SLOW);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); 
  digitalWrite(IN4, LOW);
  delay(250);
}

bool seeLine() {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  return (l >= LINE_THRESHOLD || c >= LINE_THRESHOLD || r >= LINE_THRESHOLD);
}


const unsigned long FLAME_SWEEP_BLOCK_MS = 3000;

void sweep180Down_block3s() {
  unsigned long tStart = millis();

  myservo.write(180);
  delay(10);

  for (int a = 180; a >= 0; a--) {
    myservo.write(a);
    delay(2); // 1° every 2 ms
  }

  unsigned long elapsed = millis() - tStart;
  if (elapsed < FLAME_SWEEP_BLOCK_MS) {
    delay(FLAME_SWEEP_BLOCK_MS - elapsed);
  }
}


void setup() {
  pinMode(IN1, OUTPUT); 
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); 
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); 
  pinMode(ENB, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(LEFT_SENSOR_PIN, INPUT);
  pinMode(CENTER_SENSOR_PIN, INPUT);
  pinMode(RIGHT_SENSOR_PIN, INPUT);
  digitalWrite(STBY, HIGH);

  pinMode(FLAME_PIN, INPUT);
  myservo.attach(SERVO_PIN);
  myservo.write(HOME_POS);

  Serial.begin(9600);
}


void loop() {
  int flameValue = analogRead(FLAME_PIN);
  //Serial.print("Flame: ");
  //Serial.println(flameValue);

  // If below threshold: stop, sweep (block ~3s), then resume checking
  if (flameValue < FLAME_THRESHOLD) {
    stopMotors();
    sweep180Down_block3s();
    myservo.write(HOME_POS); // go back to home after sweep
  }

  // ======= Maze logic (unchanged) =======
  int leftVal   = analogRead(LEFT_SENSOR_PIN);
  int centerVal = analogRead(CENTER_SENSOR_PIN);
  int rightVal  = analogRead(RIGHT_SENSOR_PIN);

  bool onLeft   = leftVal   >= LINE_THRESHOLD;
  bool onCenter = centerVal >= LINE_THRESHOLD;
  bool onRight  = rightVal  >= LINE_THRESHOLD;
  bool allBlack = (onLeft && onCenter && onRight);

  if (allBlack) {
    // Left-hand rule: slower-but-longer left peek first
    leftPeekSlow();
    if (seeLine()) return;

    // If left didn't stick, turn right until a line is seen (step-controlled)
    while (!seeLine()) {
      turnRightFor(SPIN_RIGHT_SPEED, SPIN_RIGHT_STEP_MS);
    }
    return;
  }
  else if (onCenter) {
    driveForwardFor(MOTOR_SPEED, 10); // tiny forward step
  }
  else if (onLeft) {
    turnLeftFor(CORRECT_SPEED, CORRECT_MS);
  }
  else if (onRight) {
    turnRightFor(CORRECT_SPEED, CORRECT_MS);
  }
  else {
    // None black: slower-longer left peek, then spin right
    leftPeekSlow();
    if (seeLine()) return;

    while (!seeLine()) {
      turnRightFor(SPIN_RIGHT_SPEED, SPIN_RIGHT_STEP_MS);
    }
    return;
  }
}
