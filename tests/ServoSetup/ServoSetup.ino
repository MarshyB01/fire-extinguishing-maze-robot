#include <Servo.h>

// Create servo objects
Servo servoBase; // Pin 3
Servo servoShoulder; // Pin 5
Servo servoElbow; // Pin 6
Servo servoClaw; // Pin 7

void setup() {
  // Attach each servo to its pin
  servoBase.attach(3);
  //servoShoulder.attach(5);
  //servoElbow.attach(6);
  //servoClaw.attach(7);
  servoShoulder.write(180);
  servoElbow.write(180);
  servoBase.write(180);

}

void loop() {
  // Sweep all servos from 0 to 180
  for (int pos = 0; pos <= 180; pos++) {
    servoBase.write(pos);
    //servoShoulder.write(pos);
    //servoElbow.write(pos);
    //servoClaw.write(pos);
    delay(10); // Small delay for smooth movement
  }

  // Sweep all servos back from 180 to 0
  for (int pos = 180; pos >= 0; pos--) {
    servoBase.write(pos);
    //servoShoulder.write(pos);
    //servoElbow.write(pos);
    //servoClaw.write(pos);
    delay(10);
  }
}