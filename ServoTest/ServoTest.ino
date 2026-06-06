#include <Servo.h>

Servo myServo;
const int SERVO_PIN = 4;

void setup() {
  Serial.begin(9600);
  myServo.attach(SERVO_PIN);
  Serial.println("Servo Test Start");
  Serial.println("Commands: 0~180 (angle), s (sweep)");
}

void loop() {
  // 시리얼로 각도 제어
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input == "s") {
      Serial.println("Sweeping 0 -> 180 -> 0");
      for (int angle = 0; angle <= 180; angle += 5) {
        myServo.write(angle);
        delay(30);
      }
      for (int angle = 180; angle >= 0; angle -= 5) {
        myServo.write(angle);
        delay(30);
      }
      Serial.println("Sweep done");
    } else {
      int angle = input.toInt();
      if (angle >= 0 && angle <= 180) {
        myServo.write(angle);
        Serial.print("Moved to ");
        Serial.print(angle);
        Serial.println(" degrees");
      } else {
        Serial.println("Invalid: enter 0~180 or 's' for sweep");
      }
    }
  }
}
