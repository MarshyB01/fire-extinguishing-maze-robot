#include <Servo.h>

#define FLAME_PIN A5     // Flame sensor analog pin
#define SERVO_PIN 10     // Servo control pin
const int THRESHOLD = 940; // Flame trigger value

Servo myServo;
int angle = 90;   // Current servo angle
int direction = 1; // 1 = moving up, -1 = moving down

void setup() {
  Serial.begin(9600);
  pinMode(FLAME_PIN, INPUT);
  myServo.attach(SERVO_PIN);
  myServo.write(angle); // Start centered
}

void loop() {
  int flameValue = analogRead(FLAME_PIN);
  Serial.println(flameValue);

  if (flameValue < THRESHOLD) {
    // Move the servo back and forth
    angle += direction * 4; // Change angle by 2 degrees
    if (angle >= 160 || angle <= 20) {
      direction = -direction; // Reverse direction at the limits
    }
    myServo.write(angle);
    delay(10); // Speed of sweep
  } 
  else {
    // No flame → keep servo in center position
    myServo.write(40);
    delay(20);
  }
}
