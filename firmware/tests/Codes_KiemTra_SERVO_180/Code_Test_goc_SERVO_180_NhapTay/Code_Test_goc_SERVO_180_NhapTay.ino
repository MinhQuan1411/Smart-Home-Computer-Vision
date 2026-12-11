#include <ESP32Servo.h>

Servo dongco;

int currentAngle = 0;

void setup()
{
Serial.begin(115200);


dongco.setPeriodHertz(50);
dongco.attach(19, 500, 2400);

dongco.write(0);

Serial.println("=================================");
Serial.println("SERVO CALIBRATION MODE");
Serial.println("Nhap goc tu 0 -> 180");
Serial.println("Vi du:");
Serial.println("0");
Serial.println("45");
Serial.println("90");
Serial.println("135");
Serial.println("180");
Serial.println("=================================");


}

void loop()
{
if (Serial.available())
{
String input = Serial.readStringUntil('\n');


    input.trim();

    int angle = input.toInt();

    if(angle >= 0 && angle <= 180)
    {
        currentAngle = angle;

        dongco.write(currentAngle);

        Serial.print("Servo Position = ");
        Serial.print(currentAngle);
        Serial.println(" deg");
    }
    else
    {
        Serial.println("Nhap goc tu 0 den 180");
    }
}

}
