#include <ESP32Servo.h>
#include <DHT.h>

// ===================================================
// SERVO CỬA BÍ MẬT (HỆ THỐNG CŨ)
// ===================================================
Servo myServo;
const int servoPin = 18;
const int limitOpenPin  = 19;
const int limitClosePin = 21;

const int servoStop  = 90;
const int servoOpen  = 0;
const int servoClose = 180;

bool opening = false;
bool closing = false;

// ===================================================
// SERVO CỬA MƯỢT 180 (HỆ THỐNG MỚI TÍCH HỢP)
// ===================================================
Servo doorServo;
#define SERVO_PIN 26
const int CLOSE_ANGLE = 38;
const int OPEN_ANGLE = 135;
int currentAngle = CLOSE_ANGLE;

// ===================================================
// MOTOR RF300 (MOS MODULE)
// ===================================================
const int motorRF300Pin = 25;

// ===================================================
// FAN 12V NHÀ BẾP (MOS MODULE)d
// ===================================================
const int fan12VPin = 33; // SỬA LỖI: Đưa về chân 12 ổn định, tránh trùng khối ADC với cảm biến
int manualFanState = LOW; 

// ===================================================
// BUZZER
// ===================================================
const int buzzerPin = 13;

// ===================================================
// DHT
// ===================================================
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ===================================================
// FLAME SENSOR
// ===================================================
const int flamePin = 32;

// ===================================================
// MQ SENSOR AO
// ===================================================
const int mqPin = 34;

// ===================================================
// NGƯỠNG KHÍ GAS
// ===================================================
int gasThreshold = 1500;

// ===================================================
// THỜI GIAN ĐỌC DHT
// ===================================================
unsigned long lastDHT = 0;

// ===================================================
// HÀM QUAY MƯỢT CHO SERVO CỬA MỚI
// ===================================================
void moveSmooth(int targetAngle)
{
    targetAngle = constrain(targetAngle, 0, 180);

    if(currentAngle < targetAngle)
    {
        for(int angle = currentAngle; angle <= targetAngle; angle++)
        {
            doorServo.write(angle);
            delay(20);
        }
    }
    else
    {
        for(int angle = currentAngle; angle >= targetAngle; angle--)
        {
            doorServo.write(angle);
            delay(20);
        }
    }

    currentAngle = targetAngle;
    Serial.print("Door Angle = ");
    Serial.println(currentAngle);
}

// ===================================================
// SETUP
// ===================================================
void setup()
{
    Serial.begin(115200);

    // ======================
    // Cấu hình Cửa bí mật (Cũ)
    // ======================
    myServo.attach(servoPin);
    myServo.write(servoStop);
    pinMode(limitOpenPin, INPUT_PULLUP);
    pinMode(limitClosePin, INPUT_PULLUP);

    // ======================
    // Cấu hình Cửa mượt mới
    // ======================
    doorServo.setPeriodHertz(50);
    doorServo.attach(SERVO_PIN, 500, 2400);
    moveSmooth(CLOSE_ANGLE);

    // ======================
    // Motor & Quạt
    // ======================
    pinMode(motorRF300Pin, OUTPUT);
    pinMode(fan12VPin, OUTPUT);
    digitalWrite(motorRF300Pin, LOW);
    digitalWrite(fan12VPin, LOW);

    // ======================
    // Buzzer
    // ======================
    pinMode(buzzerPin, OUTPUT);
    digitalWrite(buzzerPin, LOW);

    // ======================
    // Flame
    // ======================
    pinMode(flamePin, INPUT);

    // ======================
    // DHT
    // ======================
    dht.begin();

    Serial.println("=================================");
    Serial.println("SMART HOME & SMART DOOR READY");
    Serial.println("=================================");
    Serial.println("m   : Mo cua bi mat");
    Serial.println("d   : Dong cua bi mat");
    Serial.println("s   : Stop cua bi mat");
    Serial.println("r   : Reset cua bi mat");
    Serial.println("o   : Open Door (Cua muot)");
    Serial.println("c   : Close Door (Cua muot)");
    Serial.println("f1  : Bat quat FAN 12V (Thu cong)");
    Serial.println("f10 : Tat quat FAN 12V (Thu cong)");
    Serial.println("f2  : Bat quat RF300");
    Serial.println("f20 : Tat quat RF300");
    Serial.println("=================================");
}

// ===================================================
// LOOP
// ===================================================
void loop()
{
    // ==========================================
    // ĐỌC SERIAL COMMAND
    // ==========================================
    if (Serial.available())
    {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();

        if (cmd == "m")
        {
            Serial.println("Dang mo cua bi mat");
            opening = true;
            closing = false;
            myServo.write(servoOpen);
        }
        else if (cmd == "d")
        {
            Serial.println("Dang dong cua bi mat");
            closing = true;
            opening = false;
            myServo.write(servoClose);
        }
        else if (cmd == "s")
        {
            myServo.write(servoStop);
            opening = false;
            closing = false;
            Serial.println("Servo STOP");
        }
        else if (cmd == "r")
        {
            myServo.write(servoStop);
            opening = false;
            closing = false;
            Serial.println("Servo RESET");
        }
        else if (cmd == "o")
        {
            Serial.println("Opening Door...");
            moveSmooth(OPEN_ANGLE);
            Serial.println("Door Opened");
        }
        else if (cmd == "c")
        {
            Serial.println("Closing Door...");
            moveSmooth(CLOSE_ANGLE);
            Serial.println("Door Closed");
        }
        else if (cmd == "f1")
        {
            manualFanState = HIGH;
            Serial.println("FAN 12V ON (Manual)");
        }
        else if (cmd == "f10")
        {
            manualFanState = LOW;
            Serial.println("FAN 12V OFF (Manual)");
        }
        else if (cmd == "f2")
        {
            digitalWrite(motorRF300Pin, HIGH);
            Serial.println("RF300 ON");
        }
        else if (cmd == "f20")
        {
            digitalWrite(motorRF300Pin, LOW);
            Serial.println("RF300 OFF");
        }
    }

    // ==========================================
    // CÔNG TẮC HÀNH TRÌNH CỬA BÍ MẬT
    // ==========================================
    if (opening)
    {
        if (digitalRead(limitOpenPin) == LOW)
        {
            myServo.write(servoStop);
            opening = false;
            Serial.println("Da mo het");
        }
    }

    if (closing)
    {
        if (digitalRead(limitClosePin) == LOW)
        {
            myServo.write(servoStop);
            closing = false;
            Serial.println("Da dong kin");
        }
    }

    // ==========================================
    // ĐỌC DHT MỖI 2 GIÂY
    // ==========================================
    if (millis() - lastDHT >= 2000)
    {
        lastDHT = millis();
        float temperature = dht.readTemperature();
        float humidity = dht.readHumidity();

        if (!isnan(temperature) && !isnan(humidity))
        {
            Serial.print("Nhiet do: ");
            Serial.print(temperature);
            Serial.print(" C | Do am: ");
            Serial.print(humidity);
            Serial.println(" %");
        }
    }

    // ==========================================
    // FLAME SENSOR
    // ==========================================
    bool fireDetected = false;
    if (digitalRead(flamePin) == LOW) 
    {
        fireDetected = true;
    }

    // ==========================================
    // MQ SENSOR
    // ==========================================
    int gasValue = analogRead(mqPin);
    bool gasDetected = false;

    if (gasValue > gasThreshold)
    {
        gasDetected = true;
    }

    // ==========================================
    // CẢNH BÁO & ĐIỀU KHIỂN THỦ CÔNG
    // ==========================================
    if (fireDetected || gasDetected || manualFanState == HIGH)
    {
        digitalWrite(fan12VPin, HIGH);  
        
        if (fireDetected || gasDetected)
        {
            digitalWrite(buzzerPin, HIGH);
            
            static unsigned long lastWarning = 0;
            if (millis() - lastWarning > 3000)
            {
                lastWarning = millis();
                Serial.println("!!! CANH BAO CHAY/GAS !!!");
                Serial.print("Gas = ");
                Serial.println(gasValue);
            }
        }
        else
        {
            digitalWrite(buzzerPin, LOW);
        }
    }
    else
    {
        digitalWrite(fan12VPin, LOW);   
        digitalWrite(buzzerPin, LOW);   
    }
}