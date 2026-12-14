#include <ESP32Servo.h>

#define SERVO_PIN 18

Servo feederServo;

void setup() {
  Serial.begin(115200);
  feederServo.setPeriodHertz(50);
  feederServo.attach(SERVO_PIN, 500, 2400);

  Serial.println("MG996R SERVO TEST");
  Serial.println("Servo will move to 0, 90, and 180 degrees.");
}

void loop() {
  feederServo.write(0);
  Serial.println("Position: 0 degrees");
  delay(1500);

  feederServo.write(90);
  Serial.println("Position: 90 degrees");
  delay(1500);

  feederServo.write(180);
  Serial.println("Position: 180 degrees");
  delay(1500);
}
