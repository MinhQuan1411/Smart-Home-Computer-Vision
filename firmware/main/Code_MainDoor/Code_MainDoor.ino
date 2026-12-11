#include <ESP32Servo.h>

//==================================================
// KHAI BÁO SERVO
//==================================================

Servo doorServo;

// Chân tín hiệu servo
#define SERVO_PIN 19

// Góc đóng cửa
const int CLOSE_ANGLE = 38;

// Góc mở cửa
const int OPEN_ANGLE = 135;

// Góc hiện tại
int currentAngle = CLOSE_ANGLE;

//==================================================
// HÀM QUAY MƯỢT
//==================================================

void moveSmooth(int targetAngle)
{
targetAngle = constrain(targetAngle, 0, 180);


if(currentAngle < targetAngle)
{
    for(int angle = currentAngle;
        angle <= targetAngle;
        angle++)
    {
        doorServo.write(angle);
        delay(20);
    }
}
else
{
    for(int angle = currentAngle;
        angle >= targetAngle;
        angle--)
    {
        doorServo.write(angle);
        delay(20);
    }
}

currentAngle = targetAngle;

Serial.print("Door Angle = ");
Serial.println(currentAngle);


}

//==================================================
// SETUP
//==================================================

void setup()
{
Serial.begin(115200);


doorServo.setPeriodHertz(50);

doorServo.attach(
    SERVO_PIN,
    500,
    2400
);

// Đóng cửa khi khởi động
moveSmooth(CLOSE_ANGLE);

Serial.println("================================");
Serial.println("SMART DOOR READY");
Serial.println("o = Open Door");
Serial.println("c = Close Door");
Serial.println("================================");


}

//==================================================
// LOOP
//==================================================

void loop()
{
if(Serial.available())
{
char cmd = Serial.read();


    switch(cmd)
    {
        case 'o':

            Serial.println("Opening Door...");

            moveSmooth(OPEN_ANGLE);

            Serial.println("Door Opened");

            break;

        case 'c':

            Serial.println("Closing Door...");

            moveSmooth(CLOSE_ANGLE);

            Serial.println("Door Closed");

            break;
    }
}


}
