// Pin where fire sensor is connected
#define FIRE_SENSOR_PIN A5

void setup() {
  Serial.begin(9600); 
}

void loop() {
  int fireValue = analogRead(FIRE_SENSOR_PIN); // Read sensor value
  Serial.print("Fire Sensor Value: ");
  Serial.println(fireValue); // Print value to Serial Monitor
  
  delay(200);
}
