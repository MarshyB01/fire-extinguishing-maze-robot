#include <Servo.h>

#define FLAME_PIN A5
#define SERVO_PIN 10
const int THRESHOLD = 900;    // trigger when reading drops below this
const int HOME_POS = 140;      // position to return to when no flame

Servo myservo;
int pos = 0;
bool wasBelow = false;  // tracks  already below threshold

void setup() {
  myservo.attach(SERVO_PIN);
  pinMode(FLAME_PIN, INPUT);
  myservo.write(HOME_POS); // start at home position
}

void sweepOnce() {
  // 0 -> 180
  for (pos = 140; pos >= 20; pos--) {
    myservo.write(pos);
    delay(10);
  }
  for (pos = 20; pos <= 140; pos++) {
    myservo.write(pos);
    delay(10);
  }
  
}

void loop() {
  int flameValue = analogRead(FLAME_PIN);
  bool below = (flameValue < THRESHOLD);

      sweepOnce();

}
