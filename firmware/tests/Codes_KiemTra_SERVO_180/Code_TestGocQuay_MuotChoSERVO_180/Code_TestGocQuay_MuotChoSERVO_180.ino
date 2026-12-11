#include <ESP32Servo.h>

//==================================================
// KHAI BÁO SERVO
//==================================================

Servo dongco;

// Chân tín hiệu servo
#define SERVO_PIN 19

// Góc hiện tại của servo
int currentAngle = 0;

//==================================================
// HÀM QUAY MƯỢT
//==================================================
// targetAngle : góc muốn quay tới
//
// Servo sẽ không nhảy ngay tới vị trí mới
// mà sẽ đi từng độ một để chuyển động mượt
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
        dongco.write(angle);

        delay(20);

        Serial.print("Current Angle = ");
        Serial.println(angle);
    }
}
else
{
    for(int angle = currentAngle;
        angle >= targetAngle;
        angle--)
    {
        dongco.write(angle);

        delay(15);

        Serial.print("Current Angle = ");
        Serial.println(angle);
    }
}

currentAngle = targetAngle;

Serial.println("--------------------");
Serial.print("Servo Position = ");
Serial.print(currentAngle);
Serial.println(" deg");
Serial.println("--------------------");


}

//==================================================
// SETUP
//==================================================

void setup()
{
Serial.begin(115200);


// Servo chuẩn sử dụng 50Hz
dongco.setPeriodHertz(50);

// attach(GPIO, MinPulse, MaxPulse)
// 500us = 0 độ
// 2400us = 180 độ

dongco.attach(SERVO_PIN, 500, 2400);

// Đưa servo về vị trí ban đầu

dongco.write(0);

currentAngle = 0;

Serial.println("");
Serial.println("====================================");
Serial.println(" SERVO CALIBRATION MODE ");
Serial.println("====================================");
Serial.println("");
Serial.println("Nhap goc tu 0 -> 180");
Serial.println("");
Serial.println("Vi du:");
Serial.println("0");
Serial.println("45");
Serial.println("90");
Serial.println("135");
Serial.println("180");
Serial.println("");
Serial.println("+  = Tang 1 do");
Serial.println("-  = Giam 1 do");
Serial.println("");

}

//==================================================
// LOOP
//==================================================

void loop()
{
if(Serial.available())
{
String input =
Serial.readStringUntil('\n');


    input.trim();

    //----------------------------------
    // Tăng 1 độ
    //----------------------------------

    if(input == "+")
    {
        moveSmooth(currentAngle + 1);
    }

    //----------------------------------
    // Giảm 1 độ
    //----------------------------------

    else if(input == "-")
    {
        moveSmooth(currentAngle - 1);
    }

    //----------------------------------
    // Nhập trực tiếp góc
    //----------------------------------

    else
    {
        int angle = input.toInt();

        if(angle >= 0 && angle <= 180)
        {
            moveSmooth(angle);
        }
        else
        {
            Serial.println("");
            Serial.println("Nhap goc tu 0 den 180");
            Serial.println("");
        }
    }
}


}
