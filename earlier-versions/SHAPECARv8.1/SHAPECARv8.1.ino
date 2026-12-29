#include <Servo.h>

// Basic Define Parts for Pins (Motors)
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 11
#define ENA 5
#define ENB 6
#define STBY 3

// Define the 3 Line Trackers Pins
#define LEFT_SENSOR_PIN  A2
#define CENTER_SENSOR_PIN A1
#define RIGHT_SENSOR_PIN A0

// Define the Flame Sensor and Servo Pins
#define FLAME_PIN  A5
#define SERVO_PIN  10

const int FLAME_THRESHOLD = 20;   // "flame present" when reading < this
const int LOCATE_FLAME = 80;
const int HOME_POS        = 180;   // servo home position
Servo myservo; // Creates a servo Obket 


int MOTOR_SPEED = 60;              // forward speed
int TURN_SPEED  = 60;              // turning speed
const int LINE_THRESHOLD = 500;    // black ≥ 500 

int TURN_SPEED_LEFT_SLOW = 40;     // slower than TURN_SPEED

// Fine control for corrections and spin search
int CORRECT_SPEED        = 45;     // speed for small tracking corrections
//int CORRECT_MS           = 30;     // duration for each correction nudge (ms)
//int SPIN_RIGHT_SPEED     = 55;     // speed while spinning right during search
//int SPIN_RIGHT_STEP_MS   = 6;      // step delay per spin iteration (ms)

// Function to set the speed of both/ either motors
void setSpeeds(int leftPWM, int rightPWM) {
  analogWrite(ENA, leftPWM);
  analogWrite(ENB, rightPWM);
}

//... does function name
void stopMotors() {
  setSpeeds(0, 0);
}

void driveBackFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW); 
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);  
  digitalWrite(IN4, HIGH);
}
//Updated version, only drives foward (no more delay/s)
void driveForwardFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  
  digitalWrite(IN4, LOW);
}

void driveForwardFor(int speedPWM, int ms) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  
  digitalWrite(IN4, LOW);
  delay(ms);
}

//Turns left.
void turnLeftFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); 
  digitalWrite(IN4, LOW);
}

//Turns Right
void turnRightFor(int speedPWM) {
  setSpeeds(speedPWM, speedPWM);
  digitalWrite(IN1, LOW);  
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  
  digitalWrite(IN4, HIGH);
}

// Slow left peek used in node/lost-line search so coverage stays same
void leftPeekSlow() {
  setSpeeds(TURN_SPEED_LEFT_SLOW, TURN_SPEED_LEFT_SLOW);
  digitalWrite(IN1, HIGH); 
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); 
  digitalWrite(IN4, LOW);
}

//Basic function to see if any sensors are on the line. 
bool seeLine() {
  int l = analogRead(LEFT_SENSOR_PIN);
  int c = analogRead(CENTER_SENSOR_PIN);
  int r = analogRead(RIGHT_SENSOR_PIN);
  return (l >= LINE_THRESHOLD || c >= LINE_THRESHOLD || r >= LINE_THRESHOLD);
}


//Moves the servo down 180 when flame is detected (updated version - removed 3sec cooldown)
void sweep180Down_block3s() {
  myservo.write(180);
  delay(10);
  for (int a = 180; a >= 0; a--) {
    myservo.write(a);
    delay(5); // 1° every 2 ms
    
  }
  for (int a = 0; a <= 180; a++) {
    myservo.write(a);
    delay(5);
  }


}

//Setups all the pins. 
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

  // If below threshold: stop, sweep, then resume checking
  
  while (flameValue < FLAME_THRESHOLD) {
    stopMotors();
    sweep180Down_block3s();
    myservo.write(HOME_POS); // go back to home after sweep
    driveForwardFor(TURN_SPEED);
    
  }

  // ======= Maze logic  =======
  int leftVal   = analogRead(LEFT_SENSOR_PIN);
  int centerVal = analogRead(CENTER_SENSOR_PIN);
  int rightVal  = analogRead(RIGHT_SENSOR_PIN);

  bool onLeft   = leftVal   >= LINE_THRESHOLD;
  bool onCenter = centerVal >= LINE_THRESHOLD;
  bool onRight  = rightVal  >= LINE_THRESHOLD;
  bool allBlack = (onLeft && onCenter && onRight);
  bool atEnd = (centerVal > 500) && (centerVal <510); 

  if (allBlack) {
    // Left-hand rule: slower-but-longer left peek first
    leftPeekSlow();
    if (seeLine()) return;

    // If left didn't stick, turn right until a line is seen (step-controlled)
    while (!seeLine()) {
      turnRightFor(TURN_SPEED);
    }
    return;
  }
  else if(atEnd){
      //digitalWrite(STBY, LOW);
      //stopMotors();

  }
  else if (onCenter) {
    driveForwardFor(MOTOR_SPEED); // tiny forward step
  }
  else if (onLeft) {
    turnLeftFor(CORRECT_SPEED);
  }
  else if (onRight) {
    turnRightFor(CORRECT_SPEED);
  }
  
  else {
    // None black: slower-longer left peek, then spin right
    leftPeekSlow();
    if (seeLine()) return;

    while (!seeLine()) {
      turnRightFor(TURN_SPEED);
    }
    return;
  }
}
