#include<ESP32Servo.h>
Servo dongco;
void setup() {
  Serial.begin(115200);
  dongco.attach(19);
  Serial.println("=== BAT DAU TEST SERVO ===");

}
void loop()
{
  dongco.write(0);
  Serial.println("Servo = 0 do");
  delay(1000);

  dongco.write(45);
  Serial.println("Servo = 45 do");
  delay(1000);

  dongco.write(0);
  Serial.println("Servo = 0 do");
  delay(1000);

  dongco.write(90);
  Serial.println("Servo = 90 do");
  delay(1000);

  dongco.write(0);
  Serial.println("Servo = 0 do");
  delay(1000);

  dongco.write(135);
  Serial.println("Servo = 135 do");
  delay(1000);

  dongco.write(0);
  Serial.println("Servo = 0 do");
  delay(1000);

  dongco.write(180);
  Serial.println("Servo = 180 do");
  delay(1000);
}
