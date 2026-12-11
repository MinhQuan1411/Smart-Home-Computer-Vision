#include <ESP32Servo.h>

Servo myServo;

// =========================
// GPIO
// =========================
const int servoPin       = 18; // 
const int limitOpenPin   = 19; // [cite: 2]
const int limitClosePin  = 21; // [cite: 2]

// =========================
// GIÁ TRỊ SERVO 360
// =========================
const int servoStop  = 90;  // [cite: 3]
const int servoOpen  = 0;   // [cite: 4] 
const int servoClose = 180; // [cite: 4]

// =========================
// TRẠNG THÁI
// =========================
bool opening = false; // [cite: 5]
bool closing = false; // [cite: 5]

void setup()
{
    Serial.begin(115200); // [cite: 6]

    myServo.attach(servoPin); // [cite: 6]

    pinMode(limitOpenPin, INPUT_PULLUP); // [cite: 6]
    pinMode(limitClosePin, INPUT_PULLUP); // [cite: 6]

    // LỆNH ĐỒNG BỘ: Mặc định lúc nào khởi động cửa cũng tự tìm về trạng thái đóng
    Serial.println("[SETUP] He thong khoi dong. Dang kiem tra trang thai cua...");
    if (digitalRead(limitClosePin) == HIGH) { 
        // Nếu chưa chạm công tắc đóng kịch khung -> Cho servo quay đóng cửa luôn
        closing = true;
        myServo.write(servoClose);
    } else {
        myServo.write(servoStop);
        Serial.println("[STATUS] Cua dang dong san.");
    }
}

void loop()
{
    // =====================
    // ĐỌC SERIAL LỆNH TỪ PYTHON
    // =====================
    if (Serial.available()) // [cite: 9]
    {
        char command = Serial.read(); // [cite: 9]

        // Lệnh MỞ CỬA từ Python
        if (command == 'o') // [cite: 10]
        {
            Serial.println("Python lenh: Mo cua");
            opening = true; // [cite: 11]
            closing = false; // [cite: 11]
            myServo.write(servoOpen); // [cite: 11]
        }
        // Lệnh ĐÓNG CỬA từ Python
        else if (command == 'c') // [cite: 11]
        {
            Serial.println("Python lenh: Dong cua");
            closing = true; // [cite: 12]
            opening = false; // [cite: 12]
            myServo.write(servoClose); // [cite: 12]
        }
        // Lệnh dừng khẩn cấp
        else if (command == 's') // [cite: 12]
        {
            Serial.println("Dung servo khan cap");
            myServo.write(servoStop); // [cite: 13]
            opening = false; // [cite: 13]
            closing = false; // [cite: 13]
        }
    }

    // =====================
    // TỰ ĐỘNG NGẮT THEO CÔNG TẮC HÀNH TRÌNH
    // =====================
    
    // Nếu đang mở mà chạm giới hạn hành trình MỞ
    if (opening) // [cite: 14]
    {
        if (digitalRead(limitOpenPin) == LOW) // [cite: 14]
        {
            Serial.println("[LIMIT] Da mo het kịch khung -> Dung servo.");
            myServo.write(servoStop); // [cite: 15]
            opening = false; // [cite: 15]
        }
    }

    // Nếu đang đóng mà chạm giới hạn hành trình ĐÓNG
    if (closing) // [cite: 15]
    {
        if (digitalRead(limitClosePin) == LOW) // [cite: 16]
        {
            Serial.println("[LIMIT] Da dong kin cua -> Dung servo.");
            myServo.write(servoStop); // [cite: 16]
            closing = false; // [cite: 16]
        }
    }
}